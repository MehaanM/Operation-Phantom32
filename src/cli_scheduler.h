#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cli_scheduler: Schedule CLI command execution at configured times
static bool m0932_running = false;
static TaskHandle_t m0932_task = nullptr;
static uint32_t m0932_count = 0;
static uint32_t m0932_errors = 0;

static void m0932_run(void *) {
  m0932_count = 0;
  m0932_errors = 0;
  while (m0932_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0932_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0932_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0932_start(const String &q) {
  if (m0932_running)
    return false;
  m0932_running = true;
  xTaskCreate(m0932_run, "cli_scheduler", 4096, nullptr, 5, &m0932_task);
  return true;
}

static void m0932_stop() {
  m0932_running = false;
}

static void m0932_routes() {
  extern WebServer server;
  server.on("/api/cli scheduler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cli scheduler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cli scheduler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cli scheduler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cli scheduler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0932_running ? 1 : 0) + ",\"count\":" +
                    String(m0932_count) + ",\"errors\":" + String(m0932_errors) + "}");
  });
}
