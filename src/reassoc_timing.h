#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// reassoc_timing: Measure re-association response timing
static bool m0604_running = false;
static TaskHandle_t m0604_task = nullptr;
static uint32_t m0604_count = 0;
static uint32_t m0604_errors = 0;

static void m0604_run(void *) {
  m0604_count = 0;
  m0604_errors = 0;
  while (m0604_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0604_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0604_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0604_start(const String &q) {
  if (m0604_running)
    return false;
  m0604_running = true;
  xTaskCreate(m0604_run, "reassoc_timing", 4096, nullptr, 5, &m0604_task);
  return true;
}

static void m0604_stop() {
  m0604_running = false;
}

static void m0604_routes() {
  extern WebServer server;
  server.on("/api/reassoc timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("reassoc timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/reassoc timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("reassoc timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/reassoc timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0604_running ? 1 : 0) + ",\"count\":" +
                    String(m0604_count) + ",\"errors\":" + String(m0604_errors) + "}");
  });
}
