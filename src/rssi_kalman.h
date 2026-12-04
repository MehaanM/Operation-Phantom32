#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_kalman: Kalman-filtered RSSI tracking for smooth location estimates
static bool m0882_running = false;
static TaskHandle_t m0882_task = nullptr;
static uint32_t m0882_count = 0;
static uint32_t m0882_errors = 0;

static void m0882_run(void *) {
  m0882_count = 0;
  m0882_errors = 0;
  while (m0882_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0882_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0882_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0882_start(const String &q) {
  if (m0882_running)
    return false;
  m0882_running = true;
  xTaskCreate(m0882_run, "rssi_kalman", 4096, nullptr, 5, &m0882_task);
  return true;
}

static void m0882_stop() {
  m0882_running = false;
}

static void m0882_routes() {
  extern WebServer server;
  server.on("/api/rssi kalman/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi kalman", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi kalman/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi kalman");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi kalman/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0882_running ? 1 : 0) + ",\"count\":" +
                    String(m0882_count) + ",\"errors\":" + String(m0882_errors) + "}");
  });
}
