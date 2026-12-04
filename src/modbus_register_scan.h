#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// modbus_register_scan: Scan and enumerate Modbus holding registers
static bool mrs_running = false;
static TaskHandle_t mrs_task = nullptr;
static uint32_t mrs_count = 0;
static uint32_t mrs_errors = 0;

static void mrs_run(void *) {
  mrs_count = 0;
  mrs_errors = 0;
  while (mrs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mrs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mrs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mrs_start(const String &q) {
  if (mrs_running)
    return false;
  mrs_running = true;
  xTaskCreate(mrs_run, "modbus_register_scan", 4096, nullptr, 5, &mrs_task);
  return true;
}

static void mrs_stop() {
  mrs_running = false;
}

static void mrs_routes() {
  extern WebServer server;
  server.on("/api/modbus register scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("modbus register scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/modbus register scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("modbus register scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/modbus register scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mrs_running ? 1 : 0) + ",\"count\":" + String(mrs_count) +
                    ",\"errors\":" + String(mrs_errors) + "}");
  });
}
