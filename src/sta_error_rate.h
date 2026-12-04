#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_error_rate: Measure per-station frame error rate
static bool m0685_running = false;
static TaskHandle_t m0685_task = nullptr;
static uint32_t m0685_count = 0;
static uint32_t m0685_errors = 0;

static void m0685_run(void *) {
  m0685_count = 0;
  m0685_errors = 0;
  while (m0685_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0685_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0685_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0685_start(const String &q) {
  if (m0685_running)
    return false;
  m0685_running = true;
  xTaskCreate(m0685_run, "sta_error_rate", 4096, nullptr, 5, &m0685_task);
  return true;
}

static void m0685_stop() {
  m0685_running = false;
}

static void m0685_routes() {
  extern WebServer server;
  server.on("/api/sta error rate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta error rate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta error rate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta error rate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta error rate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0685_running ? 1 : 0) + ",\"count\":" +
                    String(m0685_count) + ",\"errors\":" + String(m0685_errors) + "}");
  });
}
