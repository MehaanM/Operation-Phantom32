#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// stack_monitor: Monitor task stack watermarks for all running tasks
static bool m0943_running = false;
static TaskHandle_t m0943_task = nullptr;
static uint32_t m0943_count = 0;
static uint32_t m0943_errors = 0;

static void m0943_run(void *) {
  m0943_count = 0;
  m0943_errors = 0;
  while (m0943_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0943_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0943_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0943_start(const String &q) {
  if (m0943_running)
    return false;
  m0943_running = true;
  xTaskCreate(m0943_run, "stack_monitor", 4096, nullptr, 5, &m0943_task);
  return true;
}

static void m0943_stop() {
  m0943_running = false;
}

static void m0943_routes() {
  extern WebServer server;
  server.on("/api/stack monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("stack monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/stack monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("stack monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/stack monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0943_running ? 1 : 0) + ",\"count\":" +
                    String(m0943_count) + ",\"errors\":" + String(m0943_errors) + "}");
  });
}
