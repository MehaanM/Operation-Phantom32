#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_history_adv: Advanced probe request history with IE analysis
static bool m0911_running = false;
static TaskHandle_t m0911_task = nullptr;
static uint32_t m0911_count = 0;
static uint32_t m0911_errors = 0;

static void m0911_run(void *) {
  m0911_count = 0;
  m0911_errors = 0;
  while (m0911_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0911_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0911_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0911_start(const String &q) {
  if (m0911_running)
    return false;
  m0911_running = true;
  xTaskCreate(m0911_run, "probe_history_adv", 4096, nullptr, 5, &m0911_task);
  return true;
}

static void m0911_stop() {
  m0911_running = false;
}

static void m0911_routes() {
  extern WebServer server;
  server.on("/api/probe history adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe history adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe history adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe history adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe history adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0911_running ? 1 : 0) + ",\"count\":" +
                    String(m0911_count) + ",\"errors\":" + String(m0911_errors) + "}");
  });
}
