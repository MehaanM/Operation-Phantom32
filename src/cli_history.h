#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_history: Command history with up-arrow recall over serial
static bool m0937_running = false;
static TaskHandle_t m0937_task = nullptr;
static uint32_t m0937_count = 0;
static uint32_t m0937_errors = 0;

static void m0937_run(void *) {
  m0937_count = 0;
  m0937_errors = 0;
  while (m0937_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0937_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0937_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0937_start(const String &q) {
  if (m0937_running)
    return false;
  m0937_running = true;
  xTaskCreate(m0937_run, "cli_history", 4096, nullptr, 5, &m0937_task);
  return true;
}

static void m0937_stop() {
  m0937_running = false;
}

static void m0937_routes() {
  extern WebServer server;
  server.on("/api/cli history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0937_running ? 1 : 0) + ",\"count\":" +
                    String(m0937_count) + ",\"errors\":" + String(m0937_errors) + "}");
  });
}
