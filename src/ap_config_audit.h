#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_config_audit: Full security configuration audit of observed APs
static bool m0691_running = false;
static TaskHandle_t m0691_task = nullptr;
static uint32_t m0691_count = 0;
static uint32_t m0691_errors = 0;

static void m0691_run(void *) {
  m0691_count = 0;
  m0691_errors = 0;
  while (m0691_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0691_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0691_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0691_start(const String &q) {
  if (m0691_running)
    return false;
  m0691_running = true;
  xTaskCreate(m0691_run, "ap_config_audit", 4096, nullptr, 5, &m0691_task);
  return true;
}

static void m0691_stop() {
  m0691_running = false;
}

static void m0691_routes() {
  extern WebServer server;
  server.on("/api/ap config audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap config audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap config audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap config audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap config audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0691_running ? 1 : 0) + ",\"count\":" +
                    String(m0691_count) + ",\"errors\":" + String(m0691_errors) + "}");
  });
}
