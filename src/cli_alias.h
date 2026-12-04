#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_alias: Define custom CLI command aliases
static bool m0938_running = false;
static TaskHandle_t m0938_task = nullptr;
static uint32_t m0938_count = 0;
static uint32_t m0938_errors = 0;

static void m0938_run(void *) {
  m0938_count = 0;
  m0938_errors = 0;
  while (m0938_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0938_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0938_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0938_start(const String &q) {
  if (m0938_running)
    return false;
  m0938_running = true;
  xTaskCreate(m0938_run, "cli_alias", 4096, nullptr, 5, &m0938_task);
  return true;
}

static void m0938_stop() {
  m0938_running = false;
}

static void m0938_routes() {
  extern WebServer server;
  server.on("/api/cli alias/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli alias", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli alias/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli alias");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli alias/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0938_running ? 1 : 0) + ",\"count\":" +
                    String(m0938_count) + ",\"errors\":" + String(m0938_errors) + "}");
  });
}
