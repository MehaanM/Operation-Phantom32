#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_mesh_inject: Inject BLE mesh control messages
static bool bmi_running = false;
static TaskHandle_t bmi_task = nullptr;
static uint32_t bmi_count = 0;
static uint32_t bmi_errors = 0;

static void bmi_run(void *) {
  bmi_count = 0;
  bmi_errors = 0;
  while (bmi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bmi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bmi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bmi_start(const String &q) {
  if (bmi_running)
    return false;
  bmi_running = true;
  xTaskCreate(bmi_run, "ble_mesh_inject", 4096, nullptr, 5, &bmi_task);
  return true;
}

static void bmi_stop() {
  bmi_running = false;
}

static void bmi_routes() {
  extern WebServer server;
  server.on("/api/ble mesh inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble mesh inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble mesh inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble mesh inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble mesh inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bmi_running ? 1 : 0) + ",\"count\":" + String(bmi_count) +
                    ",\"errors\":" + String(bmi_errors) + "}");
  });
}
