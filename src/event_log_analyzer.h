#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// event_log_analyzer: Analyze event logs for attack patterns and anomalies
static bool ela_running = false;
static TaskHandle_t ela_task = nullptr;
static uint32_t ela_count = 0;
static uint32_t ela_errors = 0;

static void ela_run(void *) {
  ela_count = 0;
  ela_errors = 0;
  while (ela_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ela_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ela_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ela_start(const String &q) {
  if (ela_running)
    return false;
  ela_running = true;
  xTaskCreate(ela_run, "event_log_analyzer", 4096, nullptr, 5, &ela_task);
  return true;
}

static void ela_stop() {
  ela_running = false;
}

static void ela_routes() {
  extern WebServer server;
  server.on("/api/event log analyzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("event log analyzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/event log analyzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("event log analyzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/event log analyzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ela_running ? 1 : 0) + ",\"count\":" + String(ela_count) +
                    ",\"errors\":" + String(ela_errors) + "}");
  });
}
