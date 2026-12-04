#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// trigger_on_sta: Trigger a module automatically when a target station appears
static bool tos_running = false;
static TaskHandle_t tos_task = nullptr;
static uint32_t tos_count = 0;
static uint32_t tos_errors = 0;

static void tos_run(void *) {
  tos_count = 0;
  tos_errors = 0;
  while (tos_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tos_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tos_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tos_start(const String &q) {
  if (tos_running)
    return false;
  tos_running = true;
  xTaskCreate(tos_run, "trigger_on_sta", 4096, nullptr, 5, &tos_task);
  return true;
}

static void tos_stop() {
  tos_running = false;
}

static void tos_routes() {
  extern WebServer server;
  server.on("/api/trigger on sta/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("trigger on sta", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/trigger on sta/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("trigger on sta");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/trigger on sta/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tos_running ? 1 : 0) + ",\"count\":" + String(tos_count) +
                    ",\"errors\":" + String(tos_errors) + "}");
  });
}
