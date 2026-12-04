#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_autocomplete: Tab-completion for CLI commands over serial
static bool m0936_running = false;
static TaskHandle_t m0936_task = nullptr;
static uint32_t m0936_count = 0;
static uint32_t m0936_errors = 0;

static void m0936_run(void *) {
  m0936_count = 0;
  m0936_errors = 0;
  while (m0936_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0936_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0936_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0936_start(const String &q) {
  if (m0936_running)
    return false;
  m0936_running = true;
  xTaskCreate(m0936_run, "cli_autocomplete", 4096, nullptr, 5, &m0936_task);
  return true;
}

static void m0936_stop() {
  m0936_running = false;
}

static void m0936_routes() {
  extern WebServer server;
  server.on("/api/cli autocomplete/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli autocomplete", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli autocomplete/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli autocomplete");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli autocomplete/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0936_running ? 1 : 0) + ",\"count\":" +
                    String(m0936_count) + ",\"errors\":" + String(m0936_errors) + "}");
  });
}
