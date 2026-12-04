#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// legacy_security_report: Report on legacy WEP/WPA1 networks still in use
static bool m0924_running = false;
static TaskHandle_t m0924_task = nullptr;
static uint32_t m0924_count = 0;
static uint32_t m0924_errors = 0;

static void m0924_run(void *) {
  m0924_count = 0;
  m0924_errors = 0;
  while (m0924_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0924_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0924_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0924_start(const String &q) {
  if (m0924_running)
    return false;
  m0924_running = true;
  xTaskCreate(m0924_run, "legacy_security_report", 4096, nullptr, 5, &m0924_task);
  return true;
}

static void m0924_stop() {
  m0924_running = false;
}

static void m0924_routes() {
  extern WebServer server;
  server.on("/api/legacy security report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("legacy security report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/legacy security report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("legacy security report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/legacy security report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0924_running ? 1 : 0) + ",\"count\":" +
                    String(m0924_count) + ",\"errors\":" + String(m0924_errors) + "}");
  });
}
