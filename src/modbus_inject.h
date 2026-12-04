#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// modbus_inject: Inject Modbus function codes to target devices
static bool mi3_running = false;
static TaskHandle_t mi3_task = nullptr;
static uint32_t mi3_count = 0;
static uint32_t mi3_errors = 0;

static void mi3_run(void *) {
  mi3_count = 0;
  mi3_errors = 0;
  while (mi3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi3_start(const String &q) {
  if (mi3_running)
    return false;
  mi3_running = true;
  xTaskCreate(mi3_run, "modbus_inject", 4096, nullptr, 5, &mi3_task);
  return true;
}

static void mi3_stop() {
  mi3_running = false;
}

static void mi3_routes() {
  extern WebServer server;
  server.on("/api/modbus inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("modbus inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/modbus inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("modbus inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/modbus inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi3_running ? 1 : 0) + ",\"count\":" + String(mi3_count) +
                    ",\"errors\":" + String(mi3_errors) + "}");
  });
}
