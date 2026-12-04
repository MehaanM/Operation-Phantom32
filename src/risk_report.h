#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// risk_report: Risk-ranked report of all security findings
static bool m0916_running = false;
static TaskHandle_t m0916_task = nullptr;
static uint32_t m0916_count = 0;
static uint32_t m0916_errors = 0;

static void m0916_run(void *) {
  m0916_count = 0;
  m0916_errors = 0;
  while (m0916_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0916_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0916_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0916_start(const String &q) {
  if (m0916_running)
    return false;
  m0916_running = true;
  xTaskCreate(m0916_run, "risk_report", 4096, nullptr, 5, &m0916_task);
  return true;
}

static void m0916_stop() {
  m0916_running = false;
}

static void m0916_routes() {
  extern WebServer server;
  server.on("/api/risk report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("risk report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/risk report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("risk report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/risk report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0916_running ? 1 : 0) + ",\"count\":" +
                    String(m0916_count) + ",\"errors\":" + String(m0916_errors) + "}");
  });
}
