#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_plan_audit: Audit channel plan across all observed APs
static bool m0743_running = false;
static TaskHandle_t m0743_task = nullptr;
static uint32_t m0743_count = 0;
static uint32_t m0743_errors = 0;

static void m0743_run(void *) {
  m0743_count = 0;
  m0743_errors = 0;
  while (m0743_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0743_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0743_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0743_start(const String &q) {
  if (m0743_running)
    return false;
  m0743_running = true;
  xTaskCreate(m0743_run, "channel_plan_audit", 4096, nullptr, 5, &m0743_task);
  return true;
}

static void m0743_stop() {
  m0743_running = false;
}

static void m0743_routes() {
  extern WebServer server;
  server.on("/api/channel plan audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel plan audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel plan audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel plan audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel plan audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0743_running ? 1 : 0) + ",\"count\":" +
                    String(m0743_count) + ",\"errors\":" + String(m0743_errors) + "}");
  });
}
