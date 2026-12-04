#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_lock_inject: Inject Z-Wave Door Lock command class frames
static bool m0874_running = false;
static TaskHandle_t m0874_task = nullptr;
static uint32_t m0874_count = 0;
static uint32_t m0874_errors = 0;

static void m0874_run(void *) {
  m0874_count = 0;
  m0874_errors = 0;
  while (m0874_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0874_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0874_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0874_start(const String &q) {
  if (m0874_running)
    return false;
  m0874_running = true;
  xTaskCreate(m0874_run, "zwave_lock_inject", 4096, nullptr, 5, &m0874_task);
  return true;
}

static void m0874_stop() {
  m0874_running = false;
}

static void m0874_routes() {
  extern WebServer server;
  server.on("/api/zwave lock inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave lock inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave lock inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave lock inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave lock inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0874_running ? 1 : 0) + ",\"count\":" +
                    String(m0874_count) + ",\"errors\":" + String(m0874_errors) + "}");
  });
}
