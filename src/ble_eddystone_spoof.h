#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_eddystone_spoof: Spoof Eddystone-URL/UID/TLM advertisement frames
static bool bes_running = false;
static TaskHandle_t bes_task = nullptr;
static uint32_t bes_count = 0;
static uint32_t bes_errors = 0;

static void bes_run(void *) {
  bes_count = 0;
  bes_errors = 0;
  while (bes_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bes_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bes_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bes_start(const String &q) {
  if (bes_running)
    return false;
  bes_running = true;
  xTaskCreate(bes_run, "ble_eddystone_spoof", 4096, nullptr, 5, &bes_task);
  return true;
}

static void bes_stop() {
  bes_running = false;
}

static void bes_routes() {
  extern WebServer server;
  server.on("/api/ble eddystone spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble eddystone spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble eddystone spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble eddystone spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble eddystone spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bes_running ? 1 : 0) + ",\"count\":" + String(bes_count) +
                    ",\"errors\":" + String(bes_errors) + "}");
  });
}
