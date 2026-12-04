#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_sm_fuzz: Fuzz the 802.11 authentication state machine
static bool m0760_running = false;
static TaskHandle_t m0760_task = nullptr;
static uint32_t m0760_count = 0;
static uint32_t m0760_errors = 0;

static void m0760_run(void *) {
  m0760_count = 0;
  m0760_errors = 0;
  while (m0760_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0760_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0760_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0760_start(const String &q) {
  if (m0760_running)
    return false;
  m0760_running = true;
  xTaskCreate(m0760_run, "auth_sm_fuzz", 4096, nullptr, 5, &m0760_task);
  return true;
}

static void m0760_stop() {
  m0760_running = false;
}

static void m0760_routes() {
  extern WebServer server;
  server.on("/api/auth sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0760_running ? 1 : 0) + ",\"count\":" +
                    String(m0760_count) + ",\"errors\":" + String(m0760_errors) + "}");
  });
}
