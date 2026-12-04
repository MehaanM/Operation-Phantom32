#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rogue_ap_report: Report on rogue and evil twin APs detected
static bool m0927_running = false;
static TaskHandle_t m0927_task = nullptr;
static uint32_t m0927_count = 0;
static uint32_t m0927_errors = 0;

static void m0927_run(void *) {
  m0927_count = 0;
  m0927_errors = 0;
  while (m0927_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0927_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0927_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0927_start(const String &q) {
  if (m0927_running)
    return false;
  m0927_running = true;
  xTaskCreate(m0927_run, "rogue_ap_report", 4096, nullptr, 5, &m0927_task);
  return true;
}

static void m0927_stop() {
  m0927_running = false;
}

static void m0927_routes() {
  extern WebServer server;
  server.on("/api/rogue ap report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rogue ap report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rogue ap report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rogue ap report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rogue ap report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0927_running ? 1 : 0) + ",\"count\":" +
                    String(m0927_count) + ",\"errors\":" + String(m0927_errors) + "}");
  });
}
