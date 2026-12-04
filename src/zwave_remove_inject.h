#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_remove_inject: Inject Z-Wave node removal frames
static bool m0871_running = false;
static TaskHandle_t m0871_task = nullptr;
static uint32_t m0871_count = 0;
static uint32_t m0871_errors = 0;

static void m0871_run(void *) {
  m0871_count = 0;
  m0871_errors = 0;
  while (m0871_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0871_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0871_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0871_start(const String &q) {
  if (m0871_running)
    return false;
  m0871_running = true;
  xTaskCreate(m0871_run, "zwave_remove_inject", 4096, nullptr, 5, &m0871_task);
  return true;
}

static void m0871_stop() {
  m0871_running = false;
}

static void m0871_routes() {
  extern WebServer server;
  server.on("/api/zwave remove inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave remove inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave remove inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave remove inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave remove inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0871_running ? 1 : 0) + ",\"count\":" +
                    String(m0871_count) + ",\"errors\":" + String(m0871_errors) + "}");
  });
}
