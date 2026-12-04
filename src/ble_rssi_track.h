#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_rssi_track: Build RSSI history for tracked BLE devices
static bool brt_running = false;
static TaskHandle_t brt_task = nullptr;
static uint32_t brt_count = 0;
static uint32_t brt_errors = 0;

static void brt_run(void *) {
  brt_count = 0;
  brt_errors = 0;
  while (brt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    brt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  brt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool brt_start(const String &q) {
  if (brt_running)
    return false;
  brt_running = true;
  xTaskCreate(brt_run, "ble_rssi_track", 4096, nullptr, 5, &brt_task);
  return true;
}

static void brt_stop() {
  brt_running = false;
}

static void brt_routes() {
  extern WebServer server;
  server.on("/api/ble rssi track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble rssi track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble rssi track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble rssi track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble rssi track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(brt_running ? 1 : 0) + ",\"count\":" + String(brt_count) +
                    ",\"errors\":" + String(brt_errors) + "}");
  });
}
