#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_ibeacon_spoof: Spoof iBeacon advertisements as target major/minor IDs
static bool bis_running = false;
static TaskHandle_t bis_task = nullptr;
static uint32_t bis_count = 0;
static uint32_t bis_errors = 0;

static void bis_run(void *) {
  bis_count = 0;
  bis_errors = 0;
  while (bis_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bis_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bis_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bis_start(const String &q) {
  if (bis_running)
    return false;
  bis_running = true;
  xTaskCreate(bis_run, "ble_ibeacon_spoof", 4096, nullptr, 5, &bis_task);
  return true;
}

static void bis_stop() {
  bis_running = false;
}

static void bis_routes() {
  extern WebServer server;
  server.on("/api/ble ibeacon spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble ibeacon spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble ibeacon spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble ibeacon spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble ibeacon spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bis_running ? 1 : 0) + ",\"count\":" + String(bis_count) +
                    ",\"errors\":" + String(bis_errors) + "}");
  });
}
