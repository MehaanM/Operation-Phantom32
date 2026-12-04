#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// compliance_report: Generate a WiFi security compliance report
static bool m0913_running = false;
static TaskHandle_t m0913_task = nullptr;
static uint32_t m0913_count = 0;
static uint32_t m0913_errors = 0;

static void m0913_run(void *) {
  m0913_count = 0;
  m0913_errors = 0;
  while (m0913_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0913_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0913_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0913_start(const String &q) {
  if (m0913_running)
    return false;
  m0913_running = true;
  xTaskCreate(m0913_run, "compliance_report", 4096, nullptr, 5, &m0913_task);
  return true;
}

static void m0913_stop() {
  m0913_running = false;
}

static void m0913_routes() {
  extern WebServer server;
  server.on("/api/compliance report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("compliance report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/compliance report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("compliance report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/compliance report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0913_running ? 1 : 0) + ",\"count\":" +
                    String(m0913_count) + ",\"errors\":" + String(m0913_errors) + "}");
  });
}
