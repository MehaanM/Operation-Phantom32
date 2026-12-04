#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_exposure_report: Report on client probe request exposure and privacy risk
static bool m0930_running = false;
static TaskHandle_t m0930_task = nullptr;
static uint32_t m0930_count = 0;
static uint32_t m0930_errors = 0;

static void m0930_run(void *) {
  m0930_count = 0;
  m0930_errors = 0;
  while (m0930_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0930_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0930_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0930_start(const String &q) {
  if (m0930_running)
    return false;
  m0930_running = true;
  xTaskCreate(m0930_run, "probe_exposure_report", 4096, nullptr, 5, &m0930_task);
  return true;
}

static void m0930_stop() {
  m0930_running = false;
}

static void m0930_routes() {
  extern WebServer server;
  server.on("/api/probe exposure report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe exposure report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe exposure report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe exposure report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe exposure report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0930_running ? 1 : 0) + ",\"count\":" +
                    String(m0930_count) + ",\"errors\":" + String(m0930_errors) + "}");
  });
}
