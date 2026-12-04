#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_explore_inject: Inject Z-Wave network explore frames
static bool m0869_running = false;
static TaskHandle_t m0869_task = nullptr;
static uint32_t m0869_count = 0;
static uint32_t m0869_errors = 0;

static void m0869_run(void *) {
  m0869_count = 0;
  m0869_errors = 0;
  while (m0869_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0869_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0869_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0869_start(const String &q) {
  if (m0869_running)
    return false;
  m0869_running = true;
  xTaskCreate(m0869_run, "zwave_explore_inject", 4096, nullptr, 5, &m0869_task);
  return true;
}

static void m0869_stop() {
  m0869_running = false;
}

static void m0869_routes() {
  extern WebServer server;
  server.on("/api/zwave explore inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave explore inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave explore inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave explore inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave explore inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0869_running ? 1 : 0) + ",\"count\":" +
                    String(m0869_count) + ",\"errors\":" + String(m0869_errors) + "}");
  });
}
