#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cert_report: Report on all observed certificates and their validity
static bool m0918_running = false;
static TaskHandle_t m0918_task = nullptr;
static uint32_t m0918_count = 0;
static uint32_t m0918_errors = 0;

static void m0918_run(void *) {
  m0918_count = 0;
  m0918_errors = 0;
  while (m0918_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0918_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0918_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0918_start(const String &q) {
  if (m0918_running)
    return false;
  m0918_running = true;
  xTaskCreate(m0918_run, "cert_report", 4096, nullptr, 5, &m0918_task);
  return true;
}

static void m0918_stop() {
  m0918_running = false;
}

static void m0918_routes() {
  extern WebServer server;
  server.on("/api/cert report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cert report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cert report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cert report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cert report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0918_running ? 1 : 0) + ",\"count\":" +
                    String(m0918_count) + ",\"errors\":" + String(m0918_errors) + "}");
  });
}
