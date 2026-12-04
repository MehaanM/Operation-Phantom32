#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_thermostat_inject: Inject Z-Wave Thermostat command class frames
static bool m0875_running = false;
static TaskHandle_t m0875_task = nullptr;
static uint32_t m0875_count = 0;
static uint32_t m0875_errors = 0;

static void m0875_run(void *) {
  m0875_count = 0;
  m0875_errors = 0;
  while (m0875_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0875_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0875_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0875_start(const String &q) {
  if (m0875_running)
    return false;
  m0875_running = true;
  xTaskCreate(m0875_run, "zwave_thermostat_inject", 4096, nullptr, 5, &m0875_task);
  return true;
}

static void m0875_stop() {
  m0875_running = false;
}

static void m0875_routes() {
  extern WebServer server;
  server.on("/api/zwave thermostat inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave thermostat inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave thermostat inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave thermostat inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave thermostat inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0875_running ? 1 : 0) + ",\"count\":" +
                    String(m0875_count) + ",\"errors\":" + String(m0875_errors) + "}");
  });
}
