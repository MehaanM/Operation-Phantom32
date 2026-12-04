#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_capability_audit: Audit station 802.11 capability declarations vs behaviour
static bool m0675_running = false;
static TaskHandle_t m0675_task = nullptr;
static uint32_t m0675_count = 0;
static uint32_t m0675_errors = 0;

static void m0675_run(void *) {
  m0675_count = 0;
  m0675_errors = 0;
  while (m0675_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0675_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0675_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0675_start(const String &q) {
  if (m0675_running)
    return false;
  m0675_running = true;
  xTaskCreate(m0675_run, "sta_capability_audit", 4096, nullptr, 5, &m0675_task);
  return true;
}

static void m0675_stop() {
  m0675_running = false;
}

static void m0675_routes() {
  extern WebServer server;
  server.on("/api/sta capability audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta capability audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta capability audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta capability audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta capability audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0675_running ? 1 : 0) + ",\"count\":" +
                    String(m0675_count) + ",\"errors\":" + String(m0675_errors) + "}");
  });
}
