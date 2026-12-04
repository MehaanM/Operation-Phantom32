#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rate_history: Data rate history per link over time
static bool m0909_running = false;
static TaskHandle_t m0909_task = nullptr;
static uint32_t m0909_count = 0;
static uint32_t m0909_errors = 0;

static void m0909_run(void *) {
  m0909_count = 0;
  m0909_errors = 0;
  while (m0909_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0909_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0909_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0909_start(const String &q) {
  if (m0909_running)
    return false;
  m0909_running = true;
  xTaskCreate(m0909_run, "rate_history", 4096, nullptr, 5, &m0909_task);
  return true;
}

static void m0909_stop() {
  m0909_running = false;
}

static void m0909_routes() {
  extern WebServer server;
  server.on("/api/rate history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rate history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rate history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rate history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rate history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0909_running ? 1 : 0) + ",\"count\":" +
                    String(m0909_count) + ",\"errors\":" + String(m0909_errors) + "}");
  });
}
