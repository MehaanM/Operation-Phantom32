#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// trigger_on_signal: Trigger a module when signal threshold is crossed
static bool tos1_running = false;
static TaskHandle_t tos1_task = nullptr;
static uint32_t tos1_count = 0;
static uint32_t tos1_errors = 0;

static void tos1_run(void *) {
  tos1_count = 0;
  tos1_errors = 0;
  while (tos1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tos1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tos1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tos1_start(const String &q) {
  if (tos1_running)
    return false;
  tos1_running = true;
  xTaskCreate(tos1_run, "trigger_on_signal", 4096, nullptr, 5, &tos1_task);
  return true;
}

static void tos1_stop() {
  tos1_running = false;
}

static void tos1_routes() {
  extern WebServer server;
  server.on("/api/trigger on signal/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("trigger on signal", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/trigger on signal/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("trigger on signal");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/trigger on signal/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tos1_running ? 1 : 0) + ",\"count\":" +
                    String(tos1_count) + ",\"errors\":" + String(tos1_errors) + "}");
  });
}
