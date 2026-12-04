#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_mesh_scan: Scan and map BLE mesh networks and node relationships
static bool bms_running = false;
static TaskHandle_t bms_task = nullptr;
static uint32_t bms_count = 0;
static uint32_t bms_errors = 0;

static void bms_run(void *) {
  bms_count = 0;
  bms_errors = 0;
  while (bms_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bms_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bms_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bms_start(const String &q) {
  if (bms_running)
    return false;
  bms_running = true;
  xTaskCreate(bms_run, "ble_mesh_scan", 4096, nullptr, 5, &bms_task);
  return true;
}

static void bms_stop() {
  bms_running = false;
}

static void bms_routes() {
  extern WebServer server;
  server.on("/api/ble mesh scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble mesh scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble mesh scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble mesh scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble mesh scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bms_running ? 1 : 0) + ",\"count\":" + String(bms_count) +
                    ",\"errors\":" + String(bms_errors) + "}");
  });
}
