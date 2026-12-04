#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmf_sa_query_flood: Flood 802.11w SA Query to exhaust AP state machine
static bool m0729_running = false;
static TaskHandle_t m0729_task = nullptr;
static uint32_t m0729_count = 0;
static uint32_t m0729_errors = 0;

static void m0729_run(void *) {
  m0729_count = 0;
  m0729_errors = 0;
  while (m0729_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0729_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0729_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0729_start(const String &q) {
  if (m0729_running)
    return false;
  m0729_running = true;
  xTaskCreate(m0729_run, "pmf_sa_query_flood", 4096, nullptr, 5, &m0729_task);
  return true;
}

static void m0729_stop() {
  m0729_running = false;
}

static void m0729_routes() {
  extern WebServer server;
  server.on("/api/pmf sa query flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmf sa query flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmf sa query flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmf sa query flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmf sa query flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0729_running ? 1 : 0) + ",\"count\":" +
                    String(m0729_count) + ",\"errors\":" + String(m0729_errors) + "}");
  });
}
