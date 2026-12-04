#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wide_bandwidth_inject: Inject Wide Bandwidth Channel Switch elements
static bool m0647_running = false;
static TaskHandle_t m0647_task = nullptr;
static uint32_t m0647_count = 0;
static uint32_t m0647_errors = 0;

static void m0647_run(void *) {
  m0647_count = 0;
  m0647_errors = 0;
  while (m0647_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0647_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0647_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0647_start(const String &q) {
  if (m0647_running)
    return false;
  m0647_running = true;
  xTaskCreate(m0647_run, "wide_bandwidth_inject", 4096, nullptr, 5, &m0647_task);
  return true;
}

static void m0647_stop() {
  m0647_running = false;
}

static void m0647_routes() {
  extern WebServer server;
  server.on("/api/wide bandwidth inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wide bandwidth inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wide bandwidth inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wide bandwidth inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wide bandwidth inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0647_running ? 1 : 0) + ",\"count\":" +
                    String(m0647_count) + ",\"errors\":" + String(m0647_errors) + "}");
  });
}
