#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// event_rate_monitor: Monitor event queue depth and processing rate
static bool m0946_running = false;
static TaskHandle_t m0946_task = nullptr;
static uint32_t m0946_count = 0;
static uint32_t m0946_errors = 0;

static void m0946_run(void *) {
  m0946_count = 0;
  m0946_errors = 0;
  while (m0946_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0946_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0946_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0946_start(const String &q) {
  if (m0946_running)
    return false;
  m0946_running = true;
  xTaskCreate(m0946_run, "event_rate_monitor", 4096, nullptr, 5, &m0946_task);
  return true;
}

static void m0946_stop() {
  m0946_running = false;
}

static void m0946_routes() {
  extern WebServer server;
  server.on("/api/event rate monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("event rate monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/event rate monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("event rate monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/event rate monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0946_running ? 1 : 0) + ",\"count\":" +
                    String(m0946_count) + ",\"errors\":" + String(m0946_errors) + "}");
  });
}
