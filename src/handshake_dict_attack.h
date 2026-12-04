#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_dict_attack: Dictionary attack on captured WPA2 handshakes
static bool hda_running = false;
static TaskHandle_t hda_task = nullptr;
static uint32_t hda_count = 0;
static uint32_t hda_errors = 0;

static void hda_run(void *) {
  hda_count = 0;
  hda_errors = 0;
  while (hda_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hda_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hda_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hda_start(const String &q) {
  if (hda_running)
    return false;
  hda_running = true;
  xTaskCreate(hda_run, "handshake_dict_attack", 4096, nullptr, 5, &hda_task);
  return true;
}

static void hda_stop() {
  hda_running = false;
}

static void hda_routes() {
  extern WebServer server;
  server.on("/api/handshake dict attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake dict attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake dict attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake dict attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake dict attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hda_running ? 1 : 0) + ",\"count\":" + String(hda_count) +
                    ",\"errors\":" + String(hda_errors) + "}");
  });
}
