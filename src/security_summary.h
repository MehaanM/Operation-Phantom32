#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// security_summary: One-page security summary for all observed networks
static bool m0915_running = false;
static TaskHandle_t m0915_task = nullptr;
static uint32_t m0915_count = 0;
static uint32_t m0915_errors = 0;

static void m0915_run(void *) {
  m0915_count = 0;
  m0915_errors = 0;
  while (m0915_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0915_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0915_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0915_start(const String &q) {
  if (m0915_running)
    return false;
  m0915_running = true;
  xTaskCreate(m0915_run, "security_summary", 4096, nullptr, 5, &m0915_task);
  return true;
}

static void m0915_stop() {
  m0915_running = false;
}

static void m0915_routes() {
  extern WebServer server;
  server.on("/api/security summary/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("security summary", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/security summary/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("security summary");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/security summary/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0915_running ? 1 : 0) + ",\"count\":" +
                    String(m0915_count) + ",\"errors\":" + String(m0915_errors) + "}");
  });
}
