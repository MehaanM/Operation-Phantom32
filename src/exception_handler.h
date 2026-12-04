#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// exception_handler: Custom exception handler with detailed stack traces
static bool m0950_running = false;
static TaskHandle_t m0950_task = nullptr;
static uint32_t m0950_count = 0;
static uint32_t m0950_errors = 0;

static void m0950_run(void *) {
  m0950_count = 0;
  m0950_errors = 0;
  while (m0950_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0950_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0950_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0950_start(const String &q) {
  if (m0950_running)
    return false;
  m0950_running = true;
  xTaskCreate(m0950_run, "exception_handler", 4096, nullptr, 5, &m0950_task);
  return true;
}

static void m0950_stop() {
  m0950_running = false;
}

static void m0950_routes() {
  extern WebServer server;
  server.on("/api/exception handler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("exception handler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/exception handler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("exception handler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/exception handler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0950_running ? 1 : 0) + ",\"count\":" +
                    String(m0950_count) + ",\"errors\":" + String(m0950_errors) + "}");
  });
}
