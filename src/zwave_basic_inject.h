#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_basic_inject: Inject Z-Wave Basic command class frames
static bool m0872_running = false;
static TaskHandle_t m0872_task = nullptr;
static uint32_t m0872_count = 0;
static uint32_t m0872_errors = 0;

static void m0872_run(void *) {
  m0872_count = 0;
  m0872_errors = 0;
  while (m0872_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0872_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0872_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0872_start(const String &q) {
  if (m0872_running)
    return false;
  m0872_running = true;
  xTaskCreate(m0872_run, "zwave_basic_inject", 4096, nullptr, 5, &m0872_task);
  return true;
}

static void m0872_stop() {
  m0872_running = false;
}

static void m0872_routes() {
  extern WebServer server;
  server.on("/api/zwave basic inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave basic inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave basic inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave basic inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave basic inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0872_running ? 1 : 0) + ",\"count\":" +
                    String(m0872_count) + ",\"errors\":" + String(m0872_errors) + "}");
  });
}
