#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// disassoc_timing: Measure disassociation response latency for AP profiling
static bool m0600_running = false;
static TaskHandle_t m0600_task = nullptr;
static uint32_t m0600_count = 0;
static uint32_t m0600_errors = 0;

static void m0600_run(void *) {
  m0600_count = 0;
  m0600_errors = 0;
  while (m0600_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0600_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0600_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0600_start(const String &q) {
  if (m0600_running)
    return false;
  m0600_running = true;
  xTaskCreate(m0600_run, "disassoc_timing", 4096, nullptr, 5, &m0600_task);
  return true;
}

static void m0600_stop() {
  m0600_running = false;
}

static void m0600_routes() {
  extern WebServer server;
  server.on("/api/disassoc timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("disassoc timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/disassoc timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("disassoc timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/disassoc timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0600_running ? 1 : 0) + ",\"count\":" +
                    String(m0600_count) + ",\"errors\":" + String(m0600_errors) + "}");
  });
}
