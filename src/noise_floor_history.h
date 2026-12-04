#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// noise_floor_history: Noise floor history with min/max/avg per channel
static bool m0907_running = false;
static TaskHandle_t m0907_task = nullptr;
static uint32_t m0907_count = 0;
static uint32_t m0907_errors = 0;

static void m0907_run(void *) {
  m0907_count = 0;
  m0907_errors = 0;
  while (m0907_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0907_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0907_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0907_start(const String &q) {
  if (m0907_running)
    return false;
  m0907_running = true;
  xTaskCreate(m0907_run, "noise_floor_history", 4096, nullptr, 5, &m0907_task);
  return true;
}

static void m0907_stop() {
  m0907_running = false;
}

static void m0907_routes() {
  extern WebServer server;
  server.on("/api/noise floor history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("noise floor history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/noise floor history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("noise floor history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/noise floor history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0907_running ? 1 : 0) + ",\"count\":" +
                    String(m0907_count) + ",\"errors\":" + String(m0907_errors) + "}");
  });
}
