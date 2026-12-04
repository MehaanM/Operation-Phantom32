#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_adv_timing: Analyze BLE advertisement timing intervals for device fingerprinting
static bool bat_running = false;
static TaskHandle_t bat_task = nullptr;
static uint32_t bat_count = 0;
static uint32_t bat_errors = 0;

static void bat_run(void *) {
  bat_count = 0;
  bat_errors = 0;
  while (bat_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bat_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bat_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bat_start(const String &q) {
  if (bat_running)
    return false;
  bat_running = true;
  xTaskCreate(bat_run, "ble_adv_timing", 4096, nullptr, 5, &bat_task);
  return true;
}

static void bat_stop() {
  bat_running = false;
}

static void bat_routes() {
  extern WebServer server;
  server.on("/api/ble adv timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble adv timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble adv timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble adv timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble adv timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bat_running ? 1 : 0) + ",\"count\":" + String(bat_count) +
                    ",\"errors\":" + String(bat_errors) + "}");
  });
}
