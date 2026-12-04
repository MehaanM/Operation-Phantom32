#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_bandwidth_history: Per-station bandwidth usage history
static bool m0682_running = false;
static TaskHandle_t m0682_task = nullptr;
static uint32_t m0682_count = 0;
static uint32_t m0682_errors = 0;

static void m0682_run(void *) {
  m0682_count = 0;
  m0682_errors = 0;
  while (m0682_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0682_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0682_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0682_start(const String &q) {
  if (m0682_running)
    return false;
  m0682_running = true;
  xTaskCreate(m0682_run, "sta_bandwidth_history", 4096, nullptr, 5, &m0682_task);
  return true;
}

static void m0682_stop() {
  m0682_running = false;
}

static void m0682_routes() {
  extern WebServer server;
  server.on("/api/sta bandwidth history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta bandwidth history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta bandwidth history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta bandwidth history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta bandwidth history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0682_running ? 1 : 0) + ",\"count\":" +
                    String(m0682_count) + ",\"errors\":" + String(m0682_errors) + "}");
  });
}
