#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_history: Long-term RSSI history per AP and station
static bool m0908_running = false;
static TaskHandle_t m0908_task = nullptr;
static uint32_t m0908_count = 0;
static uint32_t m0908_errors = 0;

static void m0908_run(void *) {
  m0908_count = 0;
  m0908_errors = 0;
  while (m0908_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0908_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0908_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0908_start(const String &q) {
  if (m0908_running)
    return false;
  m0908_running = true;
  xTaskCreate(m0908_run, "rssi_history", 4096, nullptr, 5, &m0908_task);
  return true;
}

static void m0908_stop() {
  m0908_running = false;
}

static void m0908_routes() {
  extern WebServer server;
  server.on("/api/rssi history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0908_running ? 1 : 0) + ",\"count\":" +
                    String(m0908_count) + ",\"errors\":" + String(m0908_errors) + "}");
  });
}
