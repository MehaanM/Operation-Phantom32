#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_export: Export handshakes in hashcat/john format for offline cracking
static bool m0722_running = false;
static TaskHandle_t m0722_task = nullptr;
static uint32_t m0722_count = 0;
static uint32_t m0722_errors = 0;

static void m0722_run(void *) {
  m0722_count = 0;
  m0722_errors = 0;
  while (m0722_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0722_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0722_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0722_start(const String &q) {
  if (m0722_running)
    return false;
  m0722_running = true;
  xTaskCreate(m0722_run, "handshake_export", 4096, nullptr, 5, &m0722_task);
  return true;
}

static void m0722_stop() {
  m0722_running = false;
}

static void m0722_routes() {
  extern WebServer server;
  server.on("/api/handshake export/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake export", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake export/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake export");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake export/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0722_running ? 1 : 0) + ",\"count\":" +
                    String(m0722_count) + ",\"errors\":" + String(m0722_errors) + "}");
  });
}
