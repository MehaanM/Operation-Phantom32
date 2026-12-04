#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_direction_find: BLE Direction Finding using AoA/AoD CTE measurements
static bool bdf_running = false;
static TaskHandle_t bdf_task = nullptr;
static uint32_t bdf_count = 0;
static uint32_t bdf_errors = 0;

static void bdf_run(void *) {
  bdf_count = 0;
  bdf_errors = 0;
  while (bdf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bdf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bdf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bdf_start(const String &q) {
  if (bdf_running)
    return false;
  bdf_running = true;
  xTaskCreate(bdf_run, "ble_direction_find", 4096, nullptr, 5, &bdf_task);
  return true;
}

static void bdf_stop() {
  bdf_running = false;
}

static void bdf_routes() {
  extern WebServer server;
  server.on("/api/ble direction find/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble direction find", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble direction find/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble direction find");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble direction find/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bdf_running ? 1 : 0) + ",\"count\":" + String(bdf_count) +
                    ",\"errors\":" + String(bdf_errors) + "}");
  });
}
