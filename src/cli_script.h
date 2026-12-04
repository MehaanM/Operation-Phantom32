#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_script: Execute a named CLI command script from SD card
static bool m0933_running = false;
static TaskHandle_t m0933_task = nullptr;
static uint32_t m0933_count = 0;
static uint32_t m0933_errors = 0;

static void m0933_run(void *) {
  m0933_count = 0;
  m0933_errors = 0;
  while (m0933_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0933_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0933_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0933_start(const String &q) {
  if (m0933_running)
    return false;
  m0933_running = true;
  xTaskCreate(m0933_run, "cli_script", 4096, nullptr, 5, &m0933_task);
  return true;
}

static void m0933_stop() {
  m0933_running = false;
}

static void m0933_routes() {
  extern WebServer server;
  server.on("/api/cli script/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli script", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli script/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli script");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli script/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0933_running ? 1 : 0) + ",\"count\":" +
                    String(m0933_count) + ",\"errors\":" + String(m0933_errors) + "}");
  });
}
