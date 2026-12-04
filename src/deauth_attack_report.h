#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_attack_report: Report on deauth attacks observed in the environment
static bool m0929_running = false;
static TaskHandle_t m0929_task = nullptr;
static uint32_t m0929_count = 0;
static uint32_t m0929_errors = 0;

static void m0929_run(void *) {
  m0929_count = 0;
  m0929_errors = 0;
  while (m0929_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0929_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0929_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0929_start(const String &q) {
  if (m0929_running)
    return false;
  m0929_running = true;
  xTaskCreate(m0929_run, "deauth_attack_report", 4096, nullptr, 5, &m0929_task);
  return true;
}

static void m0929_stop() {
  m0929_running = false;
}

static void m0929_routes() {
  extern WebServer server;
  server.on("/api/deauth attack report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth attack report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth attack report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth attack report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth attack report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0929_running ? 1 : 0) + ",\"count\":" +
                    String(m0929_count) + ",\"errors\":" + String(m0929_errors) + "}");
  });
}
