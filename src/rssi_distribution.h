#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_distribution: RSSI distribution histogram per AP and station
static bool m0902_running = false;
static TaskHandle_t m0902_task = nullptr;
static uint32_t m0902_count = 0;
static uint32_t m0902_errors = 0;

static void m0902_run(void *) {
  m0902_count = 0;
  m0902_errors = 0;
  while (m0902_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0902_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0902_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0902_start(const String &q) {
  if (m0902_running)
    return false;
  m0902_running = true;
  xTaskCreate(m0902_run, "rssi_distribution", 4096, nullptr, 5, &m0902_task);
  return true;
}

static void m0902_stop() {
  m0902_running = false;
}

static void m0902_routes() {
  extern WebServer server;
  server.on("/api/rssi distribution/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi distribution", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi distribution/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi distribution");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi distribution/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0902_running ? 1 : 0) + ",\"count\":" +
                    String(m0902_count) + ",\"errors\":" + String(m0902_errors) + "}");
  });
}
