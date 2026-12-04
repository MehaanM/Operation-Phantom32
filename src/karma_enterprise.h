#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// karma_enterprise: Karma attack advertising 802.1X enterprise capabilities
static bool m0630_running = false;
static TaskHandle_t m0630_task = nullptr;
static uint32_t m0630_count = 0;
static uint32_t m0630_errors = 0;

static void m0630_run(void *) {
  m0630_count = 0;
  m0630_errors = 0;
  while (m0630_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0630_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0630_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0630_start(const String &q) {
  if (m0630_running)
    return false;
  m0630_running = true;
  xTaskCreate(m0630_run, "karma_enterprise", 4096, nullptr, 5, &m0630_task);
  return true;
}

static void m0630_stop() {
  m0630_running = false;
}

static void m0630_routes() {
  extern WebServer server;
  server.on("/api/karma enterprise/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("karma enterprise", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/karma enterprise/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("karma enterprise");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/karma enterprise/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0630_running ? 1 : 0) + ",\"count\":" +
                    String(m0630_count) + ",\"errors\":" + String(m0630_errors) + "}");
  });
}
