#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_inject: Inject Z-Wave application layer frames
static bool m0863_running = false;
static TaskHandle_t m0863_task = nullptr;
static uint32_t m0863_count = 0;
static uint32_t m0863_errors = 0;

static void m0863_run(void *) {
  m0863_count = 0;
  m0863_errors = 0;
  while (m0863_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0863_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0863_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0863_start(const String &q) {
  if (m0863_running)
    return false;
  m0863_running = true;
  xTaskCreate(m0863_run, "zwave_inject", 4096, nullptr, 5, &m0863_task);
  return true;
}

static void m0863_stop() {
  m0863_running = false;
}

static void m0863_routes() {
  extern WebServer server;
  server.on("/api/zwave inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0863_running ? 1 : 0) + ",\"count\":" +
                    String(m0863_count) + ",\"errors\":" + String(m0863_errors) + "}");
  });
}
