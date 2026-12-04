#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coverage_heatmap: Build a coverage heatmap from collected signal data
static bool m0895_running = false;
static TaskHandle_t m0895_task = nullptr;
static uint32_t m0895_count = 0;
static uint32_t m0895_errors = 0;

static void m0895_run(void *) {
  m0895_count = 0;
  m0895_errors = 0;
  while (m0895_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0895_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0895_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0895_start(const String &q) {
  if (m0895_running)
    return false;
  m0895_running = true;
  xTaskCreate(m0895_run, "coverage_heatmap", 4096, nullptr, 5, &m0895_task);
  return true;
}

static void m0895_stop() {
  m0895_running = false;
}

static void m0895_routes() {
  extern WebServer server;
  server.on("/api/coverage heatmap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coverage heatmap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coverage heatmap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coverage heatmap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coverage heatmap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0895_running ? 1 : 0) + ",\"count\":" +
                    String(m0895_count) + ",\"errors\":" + String(m0895_errors) + "}");
  });
}
