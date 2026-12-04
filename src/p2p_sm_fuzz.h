#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// p2p_sm_fuzz: Fuzz the Wi-Fi Direct P2P state machine
static bool m0767_running = false;
static TaskHandle_t m0767_task = nullptr;
static uint32_t m0767_count = 0;
static uint32_t m0767_errors = 0;

static void m0767_run(void *) {
  m0767_count = 0;
  m0767_errors = 0;
  while (m0767_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0767_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0767_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0767_start(const String &q) {
  if (m0767_running)
    return false;
  m0767_running = true;
  xTaskCreate(m0767_run, "p2p_sm_fuzz", 4096, nullptr, 5, &m0767_task);
  return true;
}

static void m0767_stop() {
  m0767_running = false;
}

static void m0767_routes() {
  extern WebServer server;
  server.on("/api/p2p sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("p2p sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/p2p sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("p2p sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/p2p sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0767_running ? 1 : 0) + ",\"count\":" +
                    String(m0767_count) + ",\"errors\":" + String(m0767_errors) + "}");
  });
}
