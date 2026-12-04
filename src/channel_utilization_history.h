#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_utilization_history: Channel utilization history over configurable time window
static bool m0906_running = false;
static TaskHandle_t m0906_task = nullptr;
static uint32_t m0906_count = 0;
static uint32_t m0906_errors = 0;

static void m0906_run(void *) {
  m0906_count = 0;
  m0906_errors = 0;
  while (m0906_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0906_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0906_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0906_start(const String &q) {
  if (m0906_running)
    return false;
  m0906_running = true;
  xTaskCreate(m0906_run, "channel_utilization_history", 4096, nullptr, 5, &m0906_task);
  return true;
}

static void m0906_stop() {
  m0906_running = false;
}

static void m0906_routes() {
  extern WebServer server;
  server.on("/api/channel utilization history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel utilization history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel utilization history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel utilization history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel utilization history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0906_running ? 1 : 0) + ",\"count\":" +
                    String(m0906_count) + ",\"errors\":" + String(m0906_errors) + "}");
  });
}
