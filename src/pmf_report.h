#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmf_report: Report on PMF/MFP adoption across observed networks
static bool m0922_running = false;
static TaskHandle_t m0922_task = nullptr;
static uint32_t m0922_count = 0;
static uint32_t m0922_errors = 0;

static void m0922_run(void *) {
  m0922_count = 0;
  m0922_errors = 0;
  while (m0922_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0922_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0922_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0922_start(const String &q) {
  if (m0922_running)
    return false;
  m0922_running = true;
  xTaskCreate(m0922_run, "pmf_report", 4096, nullptr, 5, &m0922_task);
  return true;
}

static void m0922_stop() {
  m0922_running = false;
}

static void m0922_routes() {
  extern WebServer server;
  server.on("/api/pmf report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmf report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmf report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmf report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmf report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0922_running ? 1 : 0) + ",\"count\":" +
                    String(m0922_count) + ",\"errors\":" + String(m0922_errors) + "}");
  });
}
