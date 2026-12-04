#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// management_frame_report: Report on unprotected management frame usage
static bool m0921_running = false;
static TaskHandle_t m0921_task = nullptr;
static uint32_t m0921_count = 0;
static uint32_t m0921_errors = 0;

static void m0921_run(void *) {
  m0921_count = 0;
  m0921_errors = 0;
  while (m0921_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0921_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0921_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0921_start(const String &q) {
  if (m0921_running)
    return false;
  m0921_running = true;
  xTaskCreate(m0921_run, "management_frame_report", 4096, nullptr, 5, &m0921_task);
  return true;
}

static void m0921_stop() {
  m0921_running = false;
}

static void m0921_routes() {
  extern WebServer server;
  server.on("/api/management frame report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("management frame report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/management frame report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("management frame report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/management frame report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0921_running ? 1 : 0) + ",\"count\":" +
                    String(m0921_count) + ",\"errors\":" + String(m0921_errors) + "}");
  });
}
