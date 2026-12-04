#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mac_randomization_report: Report on MAC randomization adoption among clients
static bool m0931_running = false;
static TaskHandle_t m0931_task = nullptr;
static uint32_t m0931_count = 0;
static uint32_t m0931_errors = 0;

static void m0931_run(void *) {
  m0931_count = 0;
  m0931_errors = 0;
  while (m0931_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0931_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0931_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0931_start(const String &q) {
  if (m0931_running)
    return false;
  m0931_running = true;
  xTaskCreate(m0931_run, "mac_randomization_report", 4096, nullptr, 5, &m0931_task);
  return true;
}

static void m0931_stop() {
  m0931_running = false;
}

static void m0931_routes() {
  extern WebServer server;
  server.on("/api/mac randomization report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mac randomization report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mac randomization report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mac randomization report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mac randomization report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0931_running ? 1 : 0) + ",\"count\":" +
                    String(m0931_count) + ",\"errors\":" + String(m0931_errors) + "}");
  });
}
