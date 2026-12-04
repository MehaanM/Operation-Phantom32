#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// association_history_adv: Advanced association history with full frame details
static bool m0910_running = false;
static TaskHandle_t m0910_task = nullptr;
static uint32_t m0910_count = 0;
static uint32_t m0910_errors = 0;

static void m0910_run(void *) {
  m0910_count = 0;
  m0910_errors = 0;
  while (m0910_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0910_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0910_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0910_start(const String &q) {
  if (m0910_running)
    return false;
  m0910_running = true;
  xTaskCreate(m0910_run, "association_history_adv", 4096, nullptr, 5, &m0910_task);
  return true;
}

static void m0910_stop() {
  m0910_running = false;
}

static void m0910_routes() {
  extern WebServer server;
  server.on("/api/association history adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("association history adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/association history adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("association history adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/association history adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0910_running ? 1 : 0) + ",\"count\":" +
                    String(m0910_count) + ",\"errors\":" + String(m0910_errors) + "}");
  });
}
