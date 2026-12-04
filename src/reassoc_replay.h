#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// reassoc_replay: Replay captured re-association exchanges
static bool m0606_running = false;
static TaskHandle_t m0606_task = nullptr;
static uint32_t m0606_count = 0;
static uint32_t m0606_errors = 0;

static void m0606_run(void *) {
  m0606_count = 0;
  m0606_errors = 0;
  while (m0606_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0606_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0606_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0606_start(const String &q) {
  if (m0606_running)
    return false;
  m0606_running = true;
  xTaskCreate(m0606_run, "reassoc_replay", 4096, nullptr, 5, &m0606_task);
  return true;
}

static void m0606_stop() {
  m0606_running = false;
}

static void m0606_routes() {
  extern WebServer server;
  server.on("/api/reassoc replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("reassoc replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/reassoc replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("reassoc replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/reassoc replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0606_running ? 1 : 0) + ",\"count\":" +
                    String(m0606_count) + ",\"errors\":" + String(m0606_errors) + "}");
  });
}
