#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// modbus_coil_scan: Scan and enumerate Modbus coil registers
static bool mcs_running = false;
static TaskHandle_t mcs_task = nullptr;
static uint32_t mcs_count = 0;
static uint32_t mcs_errors = 0;

static void mcs_run(void *) {
  mcs_count = 0;
  mcs_errors = 0;
  while (mcs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mcs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mcs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mcs_start(const String &q) {
  if (mcs_running)
    return false;
  mcs_running = true;
  xTaskCreate(mcs_run, "modbus_coil_scan", 4096, nullptr, 5, &mcs_task);
  return true;
}

static void mcs_stop() {
  mcs_running = false;
}

static void mcs_routes() {
  extern WebServer server;
  server.on("/api/modbus coil scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("modbus coil scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/modbus coil scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("modbus coil scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/modbus coil scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mcs_running ? 1 : 0) + ",\"count\":" + String(mcs_count) +
                    ",\"errors\":" + String(mcs_errors) + "}");
  });
}
