#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// karma_open: Karma attack responding to open-network probe requests
static bool m0632_running = false;
static TaskHandle_t m0632_task = nullptr;
static uint32_t m0632_count = 0;
static uint32_t m0632_errors = 0;

static void m0632_run(void *) {
  m0632_count = 0;
  m0632_errors = 0;
  while (m0632_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0632_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0632_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0632_start(const String &q) {
  if (m0632_running)
    return false;
  m0632_running = true;
  xTaskCreate(m0632_run, "karma_open", 4096, nullptr, 5, &m0632_task);
  return true;
}

static void m0632_stop() {
  m0632_running = false;
}

static void m0632_routes() {
  extern WebServer server;
  server.on("/api/karma open/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("karma open", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/karma open/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("karma open");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/karma open/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0632_running ? 1 : 0) + ",\"count\":" +
                    String(m0632_count) + ",\"errors\":" + String(m0632_errors) + "}");
  });
}
