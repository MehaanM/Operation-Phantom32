#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_width_inject: Inject channel width changes to force 20MHz fallback
static bool m0644_running = false;
static TaskHandle_t m0644_task = nullptr;
static uint32_t m0644_count = 0;
static uint32_t m0644_errors = 0;

static void m0644_run(void *) {
  m0644_count = 0;
  m0644_errors = 0;
  while (m0644_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0644_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0644_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0644_start(const String &q) {
  if (m0644_running)
    return false;
  m0644_running = true;
  xTaskCreate(m0644_run, "channel_width_inject", 4096, nullptr, 5, &m0644_task);
  return true;
}

static void m0644_stop() {
  m0644_running = false;
}

static void m0644_routes() {
  extern WebServer server;
  server.on("/api/channel width inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel width inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel width inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel width inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel width inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0644_running ? 1 : 0) + ",\"count\":" +
                    String(m0644_count) + ",\"errors\":" + String(m0644_errors) + "}");
  });
}
