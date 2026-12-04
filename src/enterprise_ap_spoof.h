#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_ap_spoof: Spoof enterprise AP beacon with 802.1X SSID
static bool eas_running = false;
static TaskHandle_t eas_task = nullptr;
static uint32_t eas_count = 0;
static uint32_t eas_errors = 0;

static void eas_run(void *) {
  eas_count = 0;
  eas_errors = 0;
  while (eas_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eas_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eas_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eas_start(const String &q) {
  if (eas_running)
    return false;
  eas_running = true;
  xTaskCreate(eas_run, "enterprise_ap_spoof", 4096, nullptr, 5, &eas_task);
  return true;
}

static void eas_stop() {
  eas_running = false;
}

static void eas_routes() {
  extern WebServer server;
  server.on("/api/enterprise ap spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise ap spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise ap spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise ap spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise ap spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eas_running ? 1 : 0) + ",\"count\":" + String(eas_count) +
                    ",\"errors\":" + String(eas_errors) + "}");
  });
}
