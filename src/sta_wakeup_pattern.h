#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_wakeup_pattern: Identify station wakeup/sleep patterns from PS poll timing
static bool m0689_running = false;
static TaskHandle_t m0689_task = nullptr;
static uint32_t m0689_count = 0;
static uint32_t m0689_errors = 0;

static void m0689_run(void *) {
  m0689_count = 0;
  m0689_errors = 0;
  while (m0689_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0689_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0689_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0689_start(const String &q) {
  if (m0689_running)
    return false;
  m0689_running = true;
  xTaskCreate(m0689_run, "sta_wakeup_pattern", 4096, nullptr, 5, &m0689_task);
  return true;
}

static void m0689_stop() {
  m0689_running = false;
}

static void m0689_routes() {
  extern WebServer server;
  server.on("/api/sta wakeup pattern/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta wakeup pattern", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta wakeup pattern/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta wakeup pattern");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta wakeup pattern/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0689_running ? 1 : 0) + ",\"count\":" +
                    String(m0689_count) + ",\"errors\":" + String(m0689_errors) + "}");
  });
}
