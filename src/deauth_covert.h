#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_covert: Low-rate covert deauth avoiding pattern-based detection
static bool m0621_running = false;
static TaskHandle_t m0621_task = nullptr;
static uint32_t m0621_count = 0;
static uint32_t m0621_errors = 0;

static void m0621_run(void *) {
  m0621_count = 0;
  m0621_errors = 0;
  while (m0621_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0621_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0621_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0621_start(const String &q) {
  if (m0621_running)
    return false;
  m0621_running = true;
  xTaskCreate(m0621_run, "deauth_covert", 4096, nullptr, 5, &m0621_task);
  return true;
}

static void m0621_stop() {
  m0621_running = false;
}

static void m0621_routes() {
  extern WebServer server;
  server.on("/api/deauth covert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth covert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth covert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth covert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth covert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0621_running ? 1 : 0) + ",\"count\":" +
                    String(m0621_count) + ",\"errors\":" + String(m0621_errors) + "}");
  });
}
