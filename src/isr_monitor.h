#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// isr_monitor: Monitor interrupt service routine timing
static bool m0947_running = false;
static TaskHandle_t m0947_task = nullptr;
static uint32_t m0947_count = 0;
static uint32_t m0947_errors = 0;

static void m0947_run(void *) {
  m0947_count = 0;
  m0947_errors = 0;
  while (m0947_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0947_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0947_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0947_start(const String &q) {
  if (m0947_running)
    return false;
  m0947_running = true;
  xTaskCreate(m0947_run, "isr_monitor", 4096, nullptr, 5, &m0947_task);
  return true;
}

static void m0947_stop() {
  m0947_running = false;
}

static void m0947_routes() {
  extern WebServer server;
  server.on("/api/isr monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("isr monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/isr monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("isr monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/isr monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0947_running ? 1 : 0) + ",\"count\":" +
                    String(m0947_count) + ",\"errors\":" + String(m0947_errors) + "}");
  });
}
