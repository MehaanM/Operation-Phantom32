#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_proximity_track: Track BLE devices by proximity using RSSI thresholds
static bool bpt1_running = false;
static TaskHandle_t bpt1_task = nullptr;
static uint32_t bpt1_count = 0;
static uint32_t bpt1_errors = 0;

static void bpt1_run(void *) {
  bpt1_count = 0;
  bpt1_errors = 0;
  while (bpt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bpt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bpt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bpt1_start(const String &q) {
  if (bpt1_running)
    return false;
  bpt1_running = true;
  xTaskCreate(bpt1_run, "ble_proximity_track", 4096, nullptr, 5, &bpt1_task);
  return true;
}

static void bpt1_stop() {
  bpt1_running = false;
}

static void bpt1_routes() {
  extern WebServer server;
  server.on("/api/ble proximity track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble proximity track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble proximity track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble proximity track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble proximity track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bpt1_running ? 1 : 0) + ",\"count\":" +
                    String(bpt1_count) + ",\"errors\":" + String(bpt1_errors) + "}");
  });
}
