#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_verify: Verify captured handshake integrity and completeness
static bool m0720_running = false;
static TaskHandle_t m0720_task = nullptr;
static uint32_t m0720_count = 0;
static uint32_t m0720_errors = 0;

static void m0720_run(void *) {
  m0720_count = 0;
  m0720_errors = 0;
  while (m0720_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0720_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0720_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0720_start(const String &q) {
  if (m0720_running)
    return false;
  m0720_running = true;
  xTaskCreate(m0720_run, "handshake_verify", 4096, nullptr, 5, &m0720_task);
  return true;
}

static void m0720_stop() {
  m0720_running = false;
}

static void m0720_routes() {
  extern WebServer server;
  server.on("/api/handshake verify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake verify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake verify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake verify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake verify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0720_running ? 1 : 0) + ",\"count\":" +
                    String(m0720_count) + ",\"errors\":" + String(m0720_errors) + "}");
  });
}
