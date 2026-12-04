#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// trend_analyzer: Identify trends in network activity over time
static bool ta1_running = false;
static TaskHandle_t ta1_task = nullptr;
static uint32_t ta1_count = 0;
static uint32_t ta1_errors = 0;

static void ta1_run(void *) {
  ta1_count = 0;
  ta1_errors = 0;
  while (ta1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ta1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ta1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ta1_start(const String &q) {
  if (ta1_running)
    return false;
  ta1_running = true;
  xTaskCreate(ta1_run, "trend_analyzer", 4096, nullptr, 5, &ta1_task);
  return true;
}

static void ta1_stop() {
  ta1_running = false;
}

static void ta1_routes() {
  extern WebServer server;
  server.on("/api/trend analyzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("trend analyzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/trend analyzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("trend analyzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/trend analyzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ta1_running ? 1 : 0) + ",\"count\":" + String(ta1_count) +
                    ",\"errors\":" + String(ta1_errors) + "}");
  });
}
