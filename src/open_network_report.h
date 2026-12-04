#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// open_network_report: Report on open/unencrypted networks in range
static bool m0925_running = false;
static TaskHandle_t m0925_task = nullptr;
static uint32_t m0925_count = 0;
static uint32_t m0925_errors = 0;

static void m0925_run(void *) {
  m0925_count = 0;
  m0925_errors = 0;
  while (m0925_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0925_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0925_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0925_start(const String &q) {
  if (m0925_running)
    return false;
  m0925_running = true;
  xTaskCreate(m0925_run, "open_network_report", 4096, nullptr, 5, &m0925_task);
  return true;
}

static void m0925_stop() {
  m0925_running = false;
}

static void m0925_routes() {
  extern WebServer server;
  server.on("/api/open network report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("open network report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/open network report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("open network report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/open network report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0925_running ? 1 : 0) + ",\"count\":" +
                    String(m0925_count) + ",\"errors\":" + String(m0925_errors) + "}");
  });
}
