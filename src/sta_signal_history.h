#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_signal_history: Per-station RSSI and SNR history with timestamps
static bool m0686_running = false;
static TaskHandle_t m0686_task = nullptr;
static uint32_t m0686_count = 0;
static uint32_t m0686_errors = 0;

static void m0686_run(void *) {
  m0686_count = 0;
  m0686_errors = 0;
  while (m0686_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0686_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0686_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0686_start(const String &q) {
  if (m0686_running)
    return false;
  m0686_running = true;
  xTaskCreate(m0686_run, "sta_signal_history", 4096, nullptr, 5, &m0686_task);
  return true;
}

static void m0686_stop() {
  m0686_running = false;
}

static void m0686_routes() {
  extern WebServer server;
  server.on("/api/sta signal history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta signal history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta signal history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta signal history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta signal history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0686_running ? 1 : 0) + ",\"count\":" +
                    String(m0686_count) + ",\"errors\":" + String(m0686_errors) + "}");
  });
}
