#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// hidden_ssid_report: Report on hidden SSID networks and their true identities
static bool m0926_running = false;
static TaskHandle_t m0926_task = nullptr;
static uint32_t m0926_count = 0;
static uint32_t m0926_errors = 0;

static void m0926_run(void *) {
  m0926_count = 0;
  m0926_errors = 0;
  while (m0926_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0926_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0926_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0926_start(const String &q) {
  if (m0926_running)
    return false;
  m0926_running = true;
  xTaskCreate(m0926_run, "hidden_ssid_report", 4096, nullptr, 5, &m0926_task);
  return true;
}

static void m0926_stop() {
  m0926_running = false;
}

static void m0926_routes() {
  extern WebServer server;
  server.on("/api/hidden ssid report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("hidden ssid report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/hidden ssid report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("hidden ssid report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/hidden ssid report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0926_running ? 1 : 0) + ",\"count\":" +
                    String(m0926_count) + ",\"errors\":" + String(m0926_errors) + "}");
  });
}
