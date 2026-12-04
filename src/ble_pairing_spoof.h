#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_pairing_spoof: Spoof BLE pairing response with attacker-controlled keys
static bool bps_running = false;
static TaskHandle_t bps_task = nullptr;
static uint32_t bps_count = 0;
static uint32_t bps_errors = 0;

static void bps_run(void *) {
  bps_count = 0;
  bps_errors = 0;
  while (bps_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bps_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bps_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bps_start(const String &q) {
  if (bps_running)
    return false;
  bps_running = true;
  xTaskCreate(bps_run, "ble_pairing_spoof", 4096, nullptr, 5, &bps_task);
  return true;
}

static void bps_stop() {
  bps_running = false;
}

static void bps_routes() {
  extern WebServer server;
  server.on("/api/ble pairing spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble pairing spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble pairing spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble pairing spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble pairing spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bps_running ? 1 : 0) + ",\"count\":" + String(bps_count) +
                    ",\"errors\":" + String(bps_errors) + "}");
  });
}
