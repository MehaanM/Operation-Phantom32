#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_beam_inject: Inject Z-Wave wakeup beam frames
static bool m0868_running = false;
static TaskHandle_t m0868_task = nullptr;
static uint32_t m0868_count = 0;
static uint32_t m0868_errors = 0;

static void m0868_run(void *) {
  m0868_count = 0;
  m0868_errors = 0;
  while (m0868_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0868_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0868_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0868_start(const String &q) {
  if (m0868_running)
    return false;
  m0868_running = true;
  xTaskCreate(m0868_run, "zwave_beam_inject", 4096, nullptr, 5, &m0868_task);
  return true;
}

static void m0868_stop() {
  m0868_running = false;
}

static void m0868_routes() {
  extern WebServer server;
  server.on("/api/zwave beam inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave beam inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave beam inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave beam inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave beam inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0868_running ? 1 : 0) + ",\"count\":" +
                    String(m0868_count) + ",\"errors\":" + String(m0868_errors) + "}");
  });
}
