#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_assign_inject: Inject Z-Wave node assignment frames
static bool m0870_running = false;
static TaskHandle_t m0870_task = nullptr;
static uint32_t m0870_count = 0;
static uint32_t m0870_errors = 0;

static void m0870_run(void *) {
  m0870_count = 0;
  m0870_errors = 0;
  while (m0870_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0870_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0870_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0870_start(const String &q) {
  if (m0870_running)
    return false;
  m0870_running = true;
  xTaskCreate(m0870_run, "zwave_assign_inject", 4096, nullptr, 5, &m0870_task);
  return true;
}

static void m0870_stop() {
  m0870_running = false;
}

static void m0870_routes() {
  extern WebServer server;
  server.on("/api/zwave assign inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave assign inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave assign inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave assign inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave assign inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0870_running ? 1 : 0) + ",\"count\":" +
                    String(m0870_count) + ",\"errors\":" + String(m0870_errors) + "}");
  });
}
