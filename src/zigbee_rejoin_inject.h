#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_rejoin_inject: Inject Zigbee rejoin request frames
static bool m0855_running = false;
static TaskHandle_t m0855_task = nullptr;
static uint32_t m0855_count = 0;
static uint32_t m0855_errors = 0;

static void m0855_run(void *) {
  m0855_count = 0;
  m0855_errors = 0;
  while (m0855_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0855_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0855_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0855_start(const String &q) {
  if (m0855_running)
    return false;
  m0855_running = true;
  xTaskCreate(m0855_run, "zigbee_rejoin_inject", 4096, nullptr, 5, &m0855_task);
  return true;
}

static void m0855_stop() {
  m0855_running = false;
}

static void m0855_routes() {
  extern WebServer server;
  server.on("/api/zigbee rejoin inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee rejoin inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee rejoin inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee rejoin inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee rejoin inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0855_running ? 1 : 0) + ",\"count\":" +
                    String(m0855_count) + ",\"errors\":" + String(m0855_errors) + "}");
  });
}
