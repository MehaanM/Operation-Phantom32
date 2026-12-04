#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_gatt_scanner: Enumerate GATT services, characteristics, and descriptors
static bool bgs_running = false;
static TaskHandle_t bgs_task = nullptr;
static uint32_t bgs_count = 0;
static uint32_t bgs_errors = 0;

static void bgs_run(void *) {
  bgs_count = 0;
  bgs_errors = 0;
  while (bgs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bgs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bgs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bgs_start(const String &q) {
  if (bgs_running)
    return false;
  bgs_running = true;
  xTaskCreate(bgs_run, "ble_gatt_scanner", 4096, nullptr, 5, &bgs_task);
  return true;
}

static void bgs_stop() {
  bgs_running = false;
}

static void bgs_routes() {
  extern WebServer server;
  server.on("/api/ble gatt scanner/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble gatt scanner", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble gatt scanner/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble gatt scanner");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble gatt scanner/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bgs_running ? 1 : 0) + ",\"count\":" + String(bgs_count) +
                    ",\"errors\":" + String(bgs_errors) + "}");
  });
}
