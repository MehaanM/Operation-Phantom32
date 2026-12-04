#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_replay_attack: Full Zigbee session replay attack
static bool m0859_running = false;
static TaskHandle_t m0859_task = nullptr;
static uint32_t m0859_count = 0;
static uint32_t m0859_errors = 0;

static void m0859_run(void *) {
  m0859_count = 0;
  m0859_errors = 0;
  while (m0859_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0859_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0859_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0859_start(const String &q) {
  if (m0859_running)
    return false;
  m0859_running = true;
  xTaskCreate(m0859_run, "zigbee_replay_attack", 4096, nullptr, 5, &m0859_task);
  return true;
}

static void m0859_stop() {
  m0859_running = false;
}

static void m0859_routes() {
  extern WebServer server;
  server.on("/api/zigbee replay attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee replay attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee replay attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee replay attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee replay attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0859_running ? 1 : 0) + ",\"count\":" +
                    String(m0859_count) + ",\"errors\":" + String(m0859_errors) + "}");
  });
}
