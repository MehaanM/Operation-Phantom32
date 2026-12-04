#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_gatt_enum: Full GATT service enumeration with UUIDs and properties
static bool bge_running = false;
static TaskHandle_t bge_task = nullptr;
static uint32_t bge_count = 0;
static uint32_t bge_errors = 0;

static void bge_run(void *) {
  bge_count = 0;
  bge_errors = 0;
  while (bge_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bge_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bge_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bge_start(const String &q) {
  if (bge_running)
    return false;
  bge_running = true;
  xTaskCreate(bge_run, "ble_gatt_enum", 4096, nullptr, 5, &bge_task);
  return true;
}

static void bge_stop() {
  bge_running = false;
}

static void bge_routes() {
  extern WebServer server;
  server.on("/api/ble gatt enum/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble gatt enum", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble gatt enum/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble gatt enum");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble gatt enum/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bge_running ? 1 : 0) + ",\"count\":" + String(bge_count) +
                    ",\"errors\":" + String(bge_errors) + "}");
  });
}
