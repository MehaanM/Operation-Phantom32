#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rts_flood: Flood channel with RTS frames to maximize virtual carrier sensing
static bool rf_running = false;
static TaskHandle_t rf_task = nullptr;
static uint32_t rf_count = 0;
static uint32_t rf_errors = 0;

static void rf_run(void *) {
  rf_count = 0;
  rf_errors = 0;
  while (rf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rf_start(const String &q) {
  if (rf_running)
    return false;
  rf_running = true;
  xTaskCreate(rf_run, "rts_flood", 4096, nullptr, 5, &rf_task);
  return true;
}

static void rf_stop() {
  rf_running = false;
}

static void rf_routes() {
  extern WebServer server;
  server.on("/api/rts flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rts flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rts flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rts flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rts flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rf_running ? 1 : 0) + ",\"count\":" + String(rf_count) +
                    ",\"errors\":" + String(rf_errors) + "}");
  });
}
