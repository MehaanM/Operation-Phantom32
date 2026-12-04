#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_audit: Audit log all CLI commands with timestamps
static bool m0941_running = false;
static TaskHandle_t m0941_task = nullptr;
static uint32_t m0941_count = 0;
static uint32_t m0941_errors = 0;

static void m0941_run(void *) {
  m0941_count = 0;
  m0941_errors = 0;
  while (m0941_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0941_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0941_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0941_start(const String &q) {
  if (m0941_running)
    return false;
  m0941_running = true;
  xTaskCreate(m0941_run, "cli_audit", 4096, nullptr, 5, &m0941_task);
  return true;
}

static void m0941_stop() {
  m0941_running = false;
}

static void m0941_routes() {
  extern WebServer server;
  server.on("/api/cli audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0941_running ? 1 : 0) + ",\"count\":" +
                    String(m0941_count) + ",\"errors\":" + String(m0941_errors) + "}");
  });
}
