#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_manufacturer_spoof: Spoof BLE manufacturer-specific advertisement data
static bool bms1_running = false;
static TaskHandle_t bms1_task = nullptr;
static uint32_t bms1_count = 0;
static uint32_t bms1_errors = 0;

static void bms1_run(void *) {
  bms1_count = 0;
  bms1_errors = 0;
  while (bms1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bms1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bms1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bms1_start(const String &q) {
  if (bms1_running)
    return false;
  bms1_running = true;
  xTaskCreate(bms1_run, "ble_manufacturer_spoof", 4096, nullptr, 5, &bms1_task);
  return true;
}

static void bms1_stop() {
  bms1_running = false;
}

static void bms1_routes() {
  extern WebServer server;
  server.on("/api/ble manufacturer spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble manufacturer spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble manufacturer spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble manufacturer spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble manufacturer spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bms1_running ? 1 : 0) + ",\"count\":" +
                    String(bms1_count) + ",\"errors\":" + String(bms1_errors) + "}");
  });
}
