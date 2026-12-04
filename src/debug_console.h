#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// debug_console: Full debug console with live variable inspection
static bool m0954_running = false;
static TaskHandle_t m0954_task = nullptr;
static uint32_t m0954_count = 0;
static uint32_t m0954_errors = 0;

static void m0954_run(void *) {
  m0954_count = 0;
  m0954_errors = 0;
  while (m0954_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0954_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0954_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0954_start(const String &q) {
  if (m0954_running)
    return false;
  m0954_running = true;
  xTaskCreate(m0954_run, "debug_console", 4096, nullptr, 5, &m0954_task);
  return true;
}

static void m0954_stop() {
  m0954_running = false;
}

static void m0954_routes() {
  extern WebServer server;
  server.on("/api/debug console/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("debug console", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/debug console/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("debug console");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/debug console/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0954_running ? 1 : 0) + ",\"count\":" +
                    String(m0954_count) + ",\"errors\":" + String(m0954_errors) + "}");
  });
}
