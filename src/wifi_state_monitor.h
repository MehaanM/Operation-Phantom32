#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifi_state_monitor: Monitor WiFi driver state machine transitions
static bool m0945_running = false;
static TaskHandle_t m0945_task = nullptr;
static uint32_t m0945_count = 0;
static uint32_t m0945_errors = 0;

static void m0945_run(void *) {
  m0945_count = 0;
  m0945_errors = 0;
  while (m0945_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0945_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0945_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0945_start(const String &q) {
  if (m0945_running)
    return false;
  m0945_running = true;
  xTaskCreate(m0945_run, "wifi_state_monitor", 4096, nullptr, 5, &m0945_task);
  return true;
}

static void m0945_stop() {
  m0945_running = false;
}

static void m0945_routes() {
  extern WebServer server;
  server.on("/api/wifi state monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifi state monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifi state monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifi state monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifi state monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0945_running ? 1 : 0) + ",\"count\":" +
                    String(m0945_count) + ",\"errors\":" + String(m0945_errors) + "}");
  });
}
