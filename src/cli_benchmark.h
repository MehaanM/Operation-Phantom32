#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_benchmark: Benchmark CLI command execution timing
static bool m0940_running = false;
static TaskHandle_t m0940_task = nullptr;
static uint32_t m0940_count = 0;
static uint32_t m0940_errors = 0;

static void m0940_run(void *) {
  m0940_count = 0;
  m0940_errors = 0;
  while (m0940_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0940_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0940_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0940_start(const String &q) {
  if (m0940_running)
    return false;
  m0940_running = true;
  xTaskCreate(m0940_run, "cli_benchmark", 4096, nullptr, 5, &m0940_task);
  return true;
}

static void m0940_stop() {
  m0940_running = false;
}

static void m0940_routes() {
  extern WebServer server;
  server.on("/api/cli benchmark/start", HTTP_POST, []() {
    bool ok = tool_start("cli benchmark", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli benchmark/stop", HTTP_POST, []() {
    tool_stop("cli benchmark");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli benchmark/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0940_running ? 1 : 0) + ",\"count\":" +
                    String(m0940_count) + ",\"errors\":" + String(m0940_errors) + "}");
  });
}
