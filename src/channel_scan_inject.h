#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_scan_inject: Inject channel scan requests to trigger AP scanning
static bool m0649_running = false;
static TaskHandle_t m0649_task = nullptr;
static uint32_t m0649_count = 0;
static uint32_t m0649_errors = 0;

static void m0649_run(void *) {
  m0649_count = 0;
  m0649_errors = 0;
  while (m0649_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0649_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0649_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0649_start(const String &q) {
  if (m0649_running)
    return false;
  m0649_running = true;
  xTaskCreate(m0649_run, "channel_scan_inject", 4096, nullptr, 5, &m0649_task);
  return true;
}

static void m0649_stop() {
  m0649_running = false;
}

static void m0649_routes() {
  extern WebServer server;
  server.on("/api/channel scan inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel scan inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel scan inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel scan inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel scan inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0649_running ? 1 : 0) + ",\"count\":" +
                    String(m0649_count) + ",\"errors\":" + String(m0649_errors) + "}");
  });
}
