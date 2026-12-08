#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include "module.h"
#include "safety.h"

// ota_updater: Push firmware updates over WiFi (OTA)
// Checks a configurable URL for new firmware, downloads and flashes in-place
// SAFETY: OTA is disabled by default. The /api/ota/start endpoint returns an
// error explaining that OTA requires signed firmware verification, which is
// not yet implemented in the OTA path. Use the BrowserFlasher (web UI) path
// instead, which enforces Ed25519 signature verification via FirmwareVerifier.
// Prefix: "ota_"

static bool ota_running = false;
static TaskHandle_t ota_task = nullptr;
static uint32_t ota_errors = 0;
static uint8_t ota_progress = 0;
static char ota_status[64] = "idle";
static char ota_url[256] = "";
static char ota_version[32] = "";

static void ota_set_status(const char *s) {
  strncpy(ota_status, s, 63);
  ota_status[63] = '\0';
}

static void ota_run(void *) {
  ota_progress = 0;
  ota_set_status("connecting");

  if (WiFi.status() != WL_CONNECTED) {
    ota_set_status("error: no WiFi");
    ota_errors++;
    ota_running = false;
    ota_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }

  HTTPClient http;
  http.begin(ota_url);
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  int code = http.GET();

  if (code != HTTP_CODE_OK) {
    char buf[64];
    snprintf(buf, sizeof(buf), "error: HTTP %d", code);
    ota_set_status(buf);
    ota_errors++;
    http.end();
    ota_running = false;
    ota_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }

  int total = http.getSize();
  if (total <= 0) {
    ota_set_status("error: empty response");
    ota_errors++;
    http.end();
    ota_running = false;
    ota_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }

  ota_set_status("flashing");

  if (!Update.begin(total)) {
    ota_set_status("error: not enough space");
    ota_errors++;
    http.end();
    ota_running = false;
    ota_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }

  WiFiClient *stream = http.getStreamPtr();
  uint8_t buf[1024];
  int written = 0;

  while (ota_running && http.connected() && (written < total)) {
    int avail = stream->available();
    if (avail <= 0) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    int rd = stream->readBytes(buf, min((int)sizeof(buf), avail));
    if (rd <= 0)
      break;
    Update.write(buf, rd);
    written += rd;
    ota_progress = (uint8_t)((written * 100UL) / total);
  }

  if (Update.end(true)) {
    ota_set_status("success — rebooting");
    ota_progress = 100;
    vTaskDelay(pdMS_TO_TICKS(2000));
    ESP.restart();
  } else {
    ota_set_status("error: verification failed");
    ota_errors++;
  }

  http.end();
  ota_running = false;
  ota_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ota_start(const String &url) {
  if (ota_running)
    return false;
  if (url.length() > 0 && url.startsWith("http")) {
    strncpy(ota_url, url.c_str(), 255);
    ota_url[255] = '\0';
  }
  if (strlen(ota_url) == 0)
    return false;
  ota_running = true;
  xTaskCreate(ota_run, "ota_updater", 8192, nullptr, 5, &ota_task);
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
    server.send(403, "application/json",
                "{\"error\":\"OTA disabled — unsigned firmware rejected. "
                "Use web UI flasher with signed .ph32 images.\"}");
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
