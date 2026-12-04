#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_replay: Replay captured Matter commissioning exchanges
static bool m0834_running = false;
static TaskHandle_t m0834_task = nullptr;
static uint32_t m0834_count = 0;
static uint32_t m0834_errors = 0;

static void m0834_run(void *) {
  m0834_count = 0;
  m0834_errors = 0;
  while (m0834_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0834_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0834_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0834_start(const String &q) {
  if (m0834_running)
    return false;
  m0834_running = true;
  xTaskCreate(m0834_run, "matter_replay", 4096, nullptr, 5, &m0834_task);
  return true;
}

static void m0834_stop() {
  m0834_running = false;
}

static void m0834_routes() {
  extern WebServer server;
  server.on("/api/matter replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0834_running ? 1 : 0) + ",\"count\":" +
                    String(m0834_count) + ",\"errors\":" + String(m0834_errors) + "}");
  });
}
