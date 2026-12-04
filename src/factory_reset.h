#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// factory_reset: Factory reset trigger with configurable hold time
static bool m0953_running = false;
static TaskHandle_t m0953_task = nullptr;
static uint32_t m0953_count = 0;
static uint32_t m0953_errors = 0;

static void m0953_run(void *) {
  m0953_count = 0;
  m0953_errors = 0;
  while (m0953_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0953_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0953_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0953_start(const String &q) {
  if (m0953_running)
    return false;
  m0953_running = true;
  xTaskCreate(m0953_run, "factory_reset", 4096, nullptr, 5, &m0953_task);
  return true;
}

static void m0953_stop() {
  m0953_running = false;
}

static void m0953_routes() {
  extern WebServer server;
  server.on("/api/factory reset/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("factory reset", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/factory reset/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("factory reset");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/factory reset/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0953_running ? 1 : 0) + ",\"count\":" +
                    String(m0953_count) + ",\"errors\":" + String(m0953_errors) + "}");
  });
}
