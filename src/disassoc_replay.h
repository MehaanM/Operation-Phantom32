#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// disassoc_replay: Replay captured disassociation frame sequences
static bool m0602_running = false;
static TaskHandle_t m0602_task = nullptr;
static uint32_t m0602_count = 0;
static uint32_t m0602_errors = 0;

static void m0602_run(void *) {
  m0602_count = 0;
  m0602_errors = 0;
  while (m0602_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0602_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0602_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0602_start(const String &q) {
  if (m0602_running)
    return false;
  m0602_running = true;
  xTaskCreate(m0602_run, "disassoc_replay", 4096, nullptr, 5, &m0602_task);
  return true;
}

static void m0602_stop() {
  m0602_running = false;
}

static void m0602_routes() {
  extern WebServer server;
  server.on("/api/disassoc replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("disassoc replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/disassoc replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("disassoc replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/disassoc replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0602_running ? 1 : 0) + ",\"count\":" +
                    String(m0602_count) + ",\"errors\":" + String(m0602_errors) + "}");
  });
}
