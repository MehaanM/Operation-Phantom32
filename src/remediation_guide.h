#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// remediation_guide: Generate a remediation guide for all discovered vulnerabilities
static bool m0917_running = false;
static TaskHandle_t m0917_task = nullptr;
static uint32_t m0917_count = 0;
static uint32_t m0917_errors = 0;

static void m0917_run(void *) {
  m0917_count = 0;
  m0917_errors = 0;
  while (m0917_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0917_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0917_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0917_start(const String &q) {
  if (m0917_running)
    return false;
  m0917_running = true;
  xTaskCreate(m0917_run, "remediation_guide", 4096, nullptr, 5, &m0917_task);
  return true;
}

static void m0917_stop() {
  m0917_running = false;
}

static void m0917_routes() {
  extern WebServer server;
  server.on("/api/remediation guide/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("remediation guide", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/remediation guide/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("remediation guide");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/remediation guide/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0917_running ? 1 : 0) + ",\"count\":" +
                    String(m0917_count) + ",\"errors\":" + String(m0917_errors) + "}");
  });
}
