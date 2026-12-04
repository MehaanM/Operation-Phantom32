#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_coexistence_audit: Audit AP coexistence settings across the deployment
static bool m0699_running = false;
static TaskHandle_t m0699_task = nullptr;
static uint32_t m0699_count = 0;
static uint32_t m0699_errors = 0;

static void m0699_run(void *) {
  m0699_count = 0;
  m0699_errors = 0;
  while (m0699_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0699_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0699_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0699_start(const String &q) {
  if (m0699_running)
    return false;
  m0699_running = true;
  xTaskCreate(m0699_run, "ap_coexistence_audit", 4096, nullptr, 5, &m0699_task);
  return true;
}

static void m0699_stop() {
  m0699_running = false;
}

static void m0699_routes() {
  extern WebServer server;
  server.on("/api/ap coexistence audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap coexistence audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap coexistence audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap coexistence audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap coexistence audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0699_running ? 1 : 0) + ",\"count\":" +
                    String(m0699_count) + ",\"errors\":" + String(m0699_errors) + "}");
  });
}
