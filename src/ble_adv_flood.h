#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_adv_flood: Flood 2.4GHz with high-rate BLE advertisement packets
static bool baf_running = false;
static TaskHandle_t baf_task = nullptr;
static uint32_t baf_count = 0;
static uint32_t baf_errors = 0;

static void baf_run(void *) {
  baf_count = 0;
  baf_errors = 0;
  while (baf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    baf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  baf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool baf_start(const String &q) {
  if (baf_running)
    return false;
  baf_running = true;
  xTaskCreate(baf_run, "ble_adv_flood", 4096, nullptr, 5, &baf_task);
  return true;
}

static void baf_stop() {
  baf_running = false;
}

static void baf_routes() {
  extern WebServer server;
  server.on("/api/ble adv flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble adv flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble adv flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble adv flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble adv flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(baf_running ? 1 : 0) + ",\"count\":" + String(baf_count) +
                    ",\"errors\":" + String(baf_errors) + "}");
  });
}
