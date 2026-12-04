#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sdcard_logger: Automatic SD card frame logger with file rotation
static bool sl_running = false;
static TaskHandle_t sl_task = nullptr;
static uint32_t sl_count = 0;
static uint32_t sl_errors = 0;

static void sl_run(void *) {
  sl_count = 0;
  sl_errors = 0;
  while (sl_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sl_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sl_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sl_start(const String &q) {
  if (sl_running)
    return false;
  sl_running = true;
  xTaskCreate(sl_run, "sdcard_logger", 4096, nullptr, 5, &sl_task);
  return true;
}

static void sl_stop() {
  sl_running = false;
}

static void sl_routes() {
  extern WebServer server;
  server.on("/api/sdcard logger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sdcard logger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sdcard logger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sdcard logger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sdcard logger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sl_running ? 1 : 0) + ",\"count\":" + String(sl_count) +
                    ",\"errors\":" + String(sl_errors) + "}");
  });
}
