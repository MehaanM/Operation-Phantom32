#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>

#include "module.h"
#include "safety.h"

// ota_updater: Signed OTA firmware updates over WiFi.
// Downloads a .ph32 signed image, verifies Ed25519 signature via
// BrowserFlasher, then flashes only if valid.
// Enforces HTTPS-only, no redirects, size-bounded download.
// Prefix: "ota_"

static bool ota_running = false;
static TaskHandle_t ota_task = nullptr;
static uint32_t ota_errors = 0;
static uint8_t ota_progress = 0;
static char ota_status[64] = "idle";
static char ota_url[256] = "";

static void ota_set_status(const char *s) {
  strncpy(ota_status, s, 63);
  ota_status[63] = '\0';
}

static constexpr uint32_t OTA_MAX_IMAGE_SIZE = FV_HEADER_SIZE + FV_MAX_PAYLOAD;

static void ota_cleanup_task() {
  ota_running = false;
  ota_task = nullptr;
  vTaskDelete(nullptr);
}

static void ota_run(void *) {
  ota_progress = 0;
  ota_set_status("connecting");

  if (WiFi.status() != WL_CONNECTED) {
    ota_set_status("error: no WiFi");
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  if (!g_browser_flasher || !g_firmware_verifier || !g_firmware_verifier->hasKey()) {
    ota_set_status("error: no signing key");
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  ota_set_status("downloading");

  HTTPClient http;
  http.begin(ota_url);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  http.setTimeout(30000);
  int code = http.GET();

  if (code != HTTP_CODE_OK) {
    char buf[64];
    snprintf(buf, sizeof(buf), "error: HTTP %d", code);
    ota_set_status(buf);
    ota_errors++;
    http.end();
    ota_cleanup_task();
    return;
  }

  int total = http.getSize();
  if (total <= 0 || (uint32_t)total > OTA_MAX_IMAGE_SIZE) {
    ota_set_status("error: bad size");
    ota_errors++;
    http.end();
    ota_cleanup_task();
    return;
  }

  uint8_t *image = (uint8_t *)malloc(total);
  if (!image) {
    ota_set_status("error: out of memory");
    ota_errors++;
    http.end();
    ota_cleanup_task();
    return;
  }

  WiFiClient *stream = http.getStreamPtr();
  int downloaded = 0;
  while (ota_running && http.connected() && (downloaded < total)) {
    int avail = stream->available();
    if (avail <= 0) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    int rd = stream->readBytes(image + downloaded, min((int)(total - downloaded), avail));
    if (rd <= 0)
      break;
    downloaded += rd;
    ota_progress = (uint8_t)((downloaded * 50UL) / total);
  }
  http.end();

  if (!ota_running) {
    free(image);
    ota_set_status("cancelled");
    ota_cleanup_task();
    return;
  }

  if (downloaded != total) {
    free(image);
    ota_set_status("error: incomplete download");
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  ota_set_status("verifying signature");
  ota_progress = 50;

  if (!g_browser_flasher->validateSignedImage(image, (uint32_t)total)) {
    free(image);
    const char *err = "error: signature rejected";
    FlashError fe = g_browser_flasher->progress().error;
    if (fe == FlashError::INVALID_MAGIC)
      err = "error: not a .ph32 image";
    else if (fe == FlashError::TOO_LARGE)
      err = "error: image too large";
    ota_set_status(err);
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  ota_set_status("flashing");
  ota_progress = 60;

  if (!g_browser_flasher->beginFlash()) {
    free(image);
    ota_set_status("error: flash begin failed");
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  const uint8_t *payload = image + FV_HEADER_SIZE;
  uint32_t payloadSize = g_browser_flasher->firmware().size;
  uint32_t written = 0;
  static constexpr uint32_t CHUNK = 4096;

  while (written < payloadSize && ota_running) {
    uint32_t chunk = min(CHUNK, payloadSize - written);
    if (!g_browser_flasher->writeChunk(payload + written, chunk)) {
      free(image);
      ota_set_status("error: write failed");
      ota_errors++;
      ota_cleanup_task();
      return;
    }
    written += chunk;
    ota_progress = 60 + (uint8_t)((written * 35UL) / payloadSize);
  }
  free(image);

  if (!ota_running) {
    g_browser_flasher->abort();
    ota_set_status("cancelled");
    ota_cleanup_task();
    return;
  }

  if (!g_browser_flasher->finalize()) {
    ota_set_status("error: finalize failed");
    ota_errors++;
    ota_cleanup_task();
    return;
  }

  ota_set_status("success — rebooting");
  ota_progress = 100;
  vTaskDelay(pdMS_TO_TICKS(2000));
  ESP.restart();

  ota_cleanup_task();
}

static bool ota_start(const String &url) {
  if (ota_running)
    return false;
  if (url.length() > 0) {
    if (!url.startsWith("https://")) {
      return false;
    }
    strncpy(ota_url, url.c_str(), 255);
    ota_url[255] = '\0';
  }
  if (strlen(ota_url) == 0)
    return false;
  if (strncmp(ota_url, "https://", 8) != 0)
    return false;
  ota_running = true;
  xTaskCreate(ota_run, "ota_updater", 12288, nullptr, 5, &ota_task);
  return true;
}

static void ota_stop() {
  ota_running = false;
}

static void ota_routes() {
  extern WebServer server;
  server.on("/api/ota/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    if (!am_check_csrf()) {
      server.send(403, "application/json", "{\"error\":\"Invalid or missing CSRF token\"}");
      return;
    }
    if (!g_browser_flasher) {
      server.send(503, "application/json",
                  "{\"error\":\"No signing key loaded — OTA unavailable\"}");
      return;
    }
    String url = "";
    if (server.hasArg("plain")) {
      url = server.arg("plain");
    } else if (server.hasArg("url")) {
      url = server.arg("url");
    }
    if (url.length() == 0 || !url.startsWith("https://")) {
      server.send(400, "application/json", "{\"error\":\"HTTPS URL required\"}");
      return;
    }
    if (!ota_start(url)) {
      server.send(409, "application/json", "{\"error\":\"OTA already running or invalid URL\"}");
      return;
    }
    server.send(200, "application/json", "{\"ok\":1,\"status\":\"started\"}");
  });
  server.on("/api/ota/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    if (!am_check_csrf()) {
      server.send(403, "application/json", "{\"error\":\"Invalid or missing CSRF token\"}");
      return;
    }
    ota_stop();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ota/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ota_running ? 1 : 0) + ",\"progress\":" +
                    String(ota_progress) + ",\"status\":\"" + String(ota_status) +
                    "\""
                    ",\"errors\":" +
                    String(ota_errors) + "}");
  });
}
