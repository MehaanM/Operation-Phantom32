#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// infrastructure_detect: Detect network infrastructure devices from frame patterns
static bool m0797_running = false;
static TaskHandle_t m0797_task = nullptr;
static uint32_t m0797_count = 0;
static uint32_t m0797_errors = 0;

static void m0797_run(void *) {
  m0797_count = 0;
  m0797_errors = 0;
  while (m0797_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0797_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0797_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0797_start(const String &q) {
  if (m0797_running)
    return false;
  m0797_running = true;
  xTaskCreate(m0797_run, "infrastructure_detect", 4096, nullptr, 5, &m0797_task);
  return true;
}

static void m0797_stop() {
  m0797_running = false;
}

static void m0797_routes() {
  extern WebServer server;
  server.on("/api/infrastructure detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("infrastructure detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/infrastructure detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("infrastructure detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/infrastructure detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0797_running ? 1 : 0) + ",\"count\":" +
                    String(m0797_count) + ",\"errors\":" + String(m0797_errors) + "}");
  });
}
