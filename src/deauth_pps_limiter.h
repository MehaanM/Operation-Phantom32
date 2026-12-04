#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_pps_limiter: Deauth with configurable packets-per-second cap
static bool m0622_running = false;
static TaskHandle_t m0622_task = nullptr;
static uint32_t m0622_count = 0;
static uint32_t m0622_errors = 0;

static void m0622_run(void *) {
  m0622_count = 0;
  m0622_errors = 0;
  while (m0622_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0622_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0622_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0622_start(const String &q) {
  if (m0622_running)
    return false;
  m0622_running = true;
  xTaskCreate(m0622_run, "deauth_pps_limiter", 4096, nullptr, 5, &m0622_task);
  return true;
}

static void m0622_stop() {
  m0622_running = false;
}

static void m0622_routes() {
  extern WebServer server;
  server.on("/api/deauth pps limiter/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth pps limiter", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth pps limiter/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth pps limiter");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth pps limiter/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0622_running ? 1 : 0) + ",\"count\":" +
                    String(m0622_count) + ",\"errors\":" + String(m0622_errors) + "}");
  });
}
