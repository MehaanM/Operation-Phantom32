#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_remote: Accept CLI commands over TCP from a remote host
static bool m0934_running = false;
static TaskHandle_t m0934_task = nullptr;
static uint32_t m0934_count = 0;
static uint32_t m0934_errors = 0;

static void m0934_run(void *) {
  m0934_count = 0;
  m0934_errors = 0;
  while (m0934_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0934_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0934_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0934_start(const String &q) {
  if (m0934_running)
    return false;
  m0934_running = true;
  xTaskCreate(m0934_run, "cli_remote", 4096, nullptr, 5, &m0934_task);
  return true;
}

static void m0934_stop() {
  m0934_running = false;
}

static void m0934_routes() {
  extern WebServer server;
  server.on("/api/cli remote/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli remote", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli remote/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli remote");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli remote/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0934_running ? 1 : 0) + ",\"count\":" +
                    String(m0934_count) + ",\"errors\":" + String(m0934_errors) + "}");
  });
}
