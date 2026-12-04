#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_pairing_timing: Time BLE pairing phases to infer stack implementation
static bool bpt_running = false;
static TaskHandle_t bpt_task = nullptr;
static uint32_t bpt_count = 0;
static uint32_t bpt_errors = 0;

static void bpt_run(void *) {
  bpt_count = 0;
  bpt_errors = 0;
  while (bpt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bpt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bpt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bpt_start(const String &q) {
  if (bpt_running)
    return false;
  bpt_running = true;
  xTaskCreate(bpt_run, "ble_pairing_timing", 4096, nullptr, 5, &bpt_task);
  return true;
}

static void bpt_stop() {
  bpt_running = false;
}

static void bpt_routes() {
  extern WebServer server;
  server.on("/api/ble pairing timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble pairing timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble pairing timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble pairing timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble pairing timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bpt_running ? 1 : 0) + ",\"count\":" + String(bpt_count) +
                    ",\"errors\":" + String(bpt_errors) + "}");
  });
}
