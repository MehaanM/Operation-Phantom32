#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_fingerprint: Fingerprint Matter device vendor from advertisement data
static bool m0832_running = false;
static TaskHandle_t m0832_task = nullptr;
static uint32_t m0832_count = 0;
static uint32_t m0832_errors = 0;

static void m0832_run(void *) {
  m0832_count = 0;
  m0832_errors = 0;
  while (m0832_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0832_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0832_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0832_start(const String &q) {
  if (m0832_running)
    return false;
  m0832_running = true;
  xTaskCreate(m0832_run, "matter_fingerprint", 4096, nullptr, 5, &m0832_task);
  return true;
}

static void m0832_stop() {
  m0832_running = false;
}

static void m0832_routes() {
  extern WebServer server;
  server.on("/api/matter fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0832_running ? 1 : 0) + ",\"count\":" +
                    String(m0832_count) + ",\"errors\":" + String(m0832_errors) + "}");
  });
}
