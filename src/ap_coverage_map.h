#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_coverage_map: Map AP coverage areas using RSSI vs distance model
static bool m0696_running = false;
static TaskHandle_t m0696_task = nullptr;
static uint32_t m0696_count = 0;
static uint32_t m0696_errors = 0;

static void m0696_run(void *) {
  m0696_count = 0;
  m0696_errors = 0;
  while (m0696_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0696_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0696_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0696_start(const String &q) {
  if (m0696_running)
    return false;
  m0696_running = true;
  xTaskCreate(m0696_run, "ap_coverage_map", 4096, nullptr, 5, &m0696_task);
  return true;
}

static void m0696_stop() {
  m0696_running = false;
}

static void m0696_routes() {
  extern WebServer server;
  server.on("/api/ap coverage map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap coverage map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap coverage map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap coverage map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap coverage map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0696_running ? 1 : 0) + ",\"count\":" +
                    String(m0696_count) + ",\"errors\":" + String(m0696_errors) + "}");
  });
}
