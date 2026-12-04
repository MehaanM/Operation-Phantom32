#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_macro: Record and replay CLI macro sequences
static bool m0939_running = false;
static TaskHandle_t m0939_task = nullptr;
static uint32_t m0939_count = 0;
static uint32_t m0939_errors = 0;

static void m0939_run(void *) {
  m0939_count = 0;
  m0939_errors = 0;
  while (m0939_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0939_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0939_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0939_start(const String &q) {
  if (m0939_running)
    return false;
  m0939_running = true;
  xTaskCreate(m0939_run, "cli_macro", 4096, nullptr, 5, &m0939_task);
  return true;
}

static void m0939_stop() {
  m0939_running = false;
}

static void m0939_routes() {
  extern WebServer server;
  server.on("/api/cli macro/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli macro", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli macro/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli macro");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli macro/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0939_running ? 1 : 0) + ",\"count\":" +
                    String(m0939_count) + ",\"errors\":" + String(m0939_errors) + "}");
  });
}
