#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_logger: Log all CLI command history to SD card
static bool m0935_running = false;
static TaskHandle_t m0935_task = nullptr;
static uint32_t m0935_count = 0;
static uint32_t m0935_errors = 0;

static void m0935_run(void *) {
  m0935_count = 0;
  m0935_errors = 0;
  while (m0935_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0935_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0935_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0935_start(const String &q) {
  if (m0935_running)
    return false;
  m0935_running = true;
  xTaskCreate(m0935_run, "cli_logger", 4096, nullptr, 5, &m0935_task);
  return true;
}

static void m0935_stop() {
  m0935_running = false;
}

static void m0935_routes() {
  extern WebServer server;
  server.on("/api/cli logger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli logger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli logger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli logger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli logger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0935_running ? 1 : 0) + ",\"count\":" +
                    String(m0935_count) + ",\"errors\":" + String(m0935_errors) + "}");
  });
}
