#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmf_violation_inject: Inject unprotected mgmt frames to MFP-required APs
static bool m0728_running = false;
static TaskHandle_t m0728_task = nullptr;
static uint32_t m0728_count = 0;
static uint32_t m0728_errors = 0;

static void m0728_run(void *) {
  m0728_count = 0;
  m0728_errors = 0;
  while (m0728_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0728_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0728_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0728_start(const String &q) {
  if (m0728_running)
    return false;
  m0728_running = true;
  xTaskCreate(m0728_run, "pmf_violation_inject", 4096, nullptr, 5, &m0728_task);
  return true;
}

static void m0728_stop() {
  m0728_running = false;
}

static void m0728_routes() {
  extern WebServer server;
  server.on("/api/pmf violation inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmf violation inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmf violation inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmf violation inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmf violation inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0728_running ? 1 : 0) + ",\"count\":" +
                    String(m0728_count) + ",\"errors\":" + String(m0728_errors) + "}");
  });
}
