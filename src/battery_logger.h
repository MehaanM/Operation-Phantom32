#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// battery_logger: Log battery voltage over time for power analysis
static bool bl_running = false;
static TaskHandle_t bl_task = nullptr;
static uint32_t bl_count = 0;
static uint32_t bl_errors = 0;

static void bl_run(void *) {
  bl_count = 0;
  bl_errors = 0;
  while (bl_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bl_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bl_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bl_start(const String &q) {
  if (bl_running)
    return false;
  bl_running = true;
  xTaskCreate(bl_run, "battery_logger", 4096, nullptr, 5, &bl_task);
  return true;
}

static void bl_stop() {
  bl_running = false;
}

static void bl_routes() {
  extern WebServer server;
  server.on("/api/battery logger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("battery logger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/battery logger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("battery logger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/battery logger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bl_running ? 1 : 0) + ",\"count\":" + String(bl_count) +
                    ",\"errors\":" + String(bl_errors) + "}");
  });
}
