#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_switch_inject: Inject Z-Wave Binary/Multilevel Switch command frames
static bool m0873_running = false;
static TaskHandle_t m0873_task = nullptr;
static uint32_t m0873_count = 0;
static uint32_t m0873_errors = 0;

static void m0873_run(void *) {
  m0873_count = 0;
  m0873_errors = 0;
  while (m0873_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0873_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0873_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0873_start(const String &q) {
  if (m0873_running)
    return false;
  m0873_running = true;
  xTaskCreate(m0873_run, "zwave_switch_inject", 4096, nullptr, 5, &m0873_task);
  return true;
}

static void m0873_stop() {
  m0873_running = false;
}

static void m0873_routes() {
  extern WebServer server;
  server.on("/api/zwave switch inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave switch inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave switch inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave switch inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave switch inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0873_running ? 1 : 0) + ",\"count\":" +
                    String(m0873_count) + ",\"errors\":" + String(m0873_errors) + "}");
  });
}
