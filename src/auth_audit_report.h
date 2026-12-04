#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_audit_report: Report on authentication methods used across all networks
static bool m0920_running = false;
static TaskHandle_t m0920_task = nullptr;
static uint32_t m0920_count = 0;
static uint32_t m0920_errors = 0;

static void m0920_run(void *) {
  m0920_count = 0;
  m0920_errors = 0;
  while (m0920_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0920_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0920_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0920_start(const String &q) {
  if (m0920_running)
    return false;
  m0920_running = true;
  xTaskCreate(m0920_run, "auth_audit_report", 4096, nullptr, 5, &m0920_task);
  return true;
}

static void m0920_stop() {
  m0920_running = false;
}

static void m0920_routes() {
  extern WebServer server;
  server.on("/api/auth audit report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth audit report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth audit report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth audit report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth audit report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0920_running ? 1 : 0) + ",\"count\":" +
                    String(m0920_count) + ",\"errors\":" + String(m0920_errors) + "}");
  });
}
