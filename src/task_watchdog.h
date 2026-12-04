#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// task_watchdog: Per-task watchdog timer with configurable timeouts
static bool m0948_running = false;
static TaskHandle_t m0948_task = nullptr;
static uint32_t m0948_count = 0;
static uint32_t m0948_errors = 0;

static void m0948_run(void *) {
  m0948_count = 0;
  m0948_errors = 0;
  while (m0948_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0948_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0948_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0948_start(const String &q) {
  if (m0948_running)
    return false;
  m0948_running = true;
  xTaskCreate(m0948_run, "task_watchdog", 4096, nullptr, 5, &m0948_task);
  return true;
}

static void m0948_stop() {
  m0948_running = false;
}

static void m0948_routes() {
  extern WebServer server;
  server.on("/api/task watchdog/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("task watchdog", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/task watchdog/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("task watchdog");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/task watchdog/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0948_running ? 1 : 0) + ",\"count\":" +
                    String(m0948_count) + ",\"errors\":" + String(m0948_errors) + "}");
  });
}
