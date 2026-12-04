#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coverage_gap_detect: Detect coverage gaps from RSSI topology data
static bool m0741_running = false;
static TaskHandle_t m0741_task = nullptr;
static uint32_t m0741_count = 0;
static uint32_t m0741_errors = 0;

static void m0741_run(void *) {
  m0741_count = 0;
  m0741_errors = 0;
  while (m0741_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0741_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0741_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0741_start(const String &q) {
  if (m0741_running)
    return false;
  m0741_running = true;
  xTaskCreate(m0741_run, "coverage_gap_detect", 4096, nullptr, 5, &m0741_task);
  return true;
}

static void m0741_stop() {
  m0741_running = false;
}

static void m0741_routes() {
  extern WebServer server;
  server.on("/api/coverage gap detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coverage gap detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coverage gap detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coverage gap detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coverage gap detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0741_running ? 1 : 0) + ",\"count\":" +
                    String(m0741_count) + ",\"errors\":" + String(m0741_errors) + "}");
  });
}
