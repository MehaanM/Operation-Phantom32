#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enc_audit_report: Report on encryption standards used across all networks
static bool m0919_running = false;
static TaskHandle_t m0919_task = nullptr;
static uint32_t m0919_count = 0;
static uint32_t m0919_errors = 0;

static void m0919_run(void *) {
  m0919_count = 0;
  m0919_errors = 0;
  while (m0919_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0919_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0919_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0919_start(const String &q) {
  if (m0919_running)
    return false;
  m0919_running = true;
  xTaskCreate(m0919_run, "enc_audit_report", 4096, nullptr, 5, &m0919_task);
  return true;
}

static void m0919_stop() {
  m0919_running = false;
}

static void m0919_routes() {
  extern WebServer server;
  server.on("/api/enc audit report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enc audit report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enc audit report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enc audit report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enc audit report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0919_running ? 1 : 0) + ",\"count\":" +
                    String(m0919_count) + ",\"errors\":" + String(m0919_errors) + "}");
  });
}
