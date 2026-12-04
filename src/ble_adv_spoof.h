#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_adv_spoof: Spoof BLE advertisement packets as a specific device type
static bool bas_running = false;
static TaskHandle_t bas_task = nullptr;
static uint32_t bas_count = 0;
static uint32_t bas_errors = 0;

static void bas_run(void *) {
  bas_count = 0;
  bas_errors = 0;
  while (bas_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bas_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bas_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bas_start(const String &q) {
  if (bas_running)
    return false;
  bas_running = true;
  xTaskCreate(bas_run, "ble_adv_spoof", 4096, nullptr, 5, &bas_task);
  return true;
}

static void bas_stop() {
  bas_running = false;
}

static void bas_routes() {
  extern WebServer server;
  server.on("/api/ble adv spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble adv spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble adv spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble adv spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble adv spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bas_running ? 1 : 0) + ",\"count\":" + String(bas_count) +
                    ",\"errors\":" + String(bas_errors) + "}");
  });
}
