#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vuln_report: Generate a vulnerability report for all observed networks
static bool m0912_running = false;
static TaskHandle_t m0912_task = nullptr;
static uint32_t m0912_count = 0;
static uint32_t m0912_errors = 0;

static void m0912_run(void *) {
  m0912_count = 0;
  m0912_errors = 0;
  while (m0912_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0912_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0912_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0912_start(const String &q) {
  if (m0912_running)
    return false;
  m0912_running = true;
  xTaskCreate(m0912_run, "vuln_report", 4096, nullptr, 5, &m0912_task);
  return true;
}

static void m0912_stop() {
  m0912_running = false;
}

static void m0912_routes() {
  extern WebServer server;
  server.on("/api/vuln report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vuln report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vuln report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vuln report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vuln report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0912_running ? 1 : 0) + ",\"count\":" +
                    String(m0912_count) + ",\"errors\":" + String(m0912_errors) + "}");
  });
}
