#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_fingerprint: RSSI fingerprinting for location zone classification
static bool m0881_running = false;
static TaskHandle_t m0881_task = nullptr;
static uint32_t m0881_count = 0;
static uint32_t m0881_errors = 0;

static void m0881_run(void *) {
  m0881_count = 0;
  m0881_errors = 0;
  while (m0881_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0881_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0881_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0881_start(const String &q) {
  if (m0881_running)
    return false;
  m0881_running = true;
  xTaskCreate(m0881_run, "rssi_fingerprint", 4096, nullptr, 5, &m0881_task);
  return true;
}

static void m0881_stop() {
  m0881_running = false;
}

static void m0881_routes() {
  extern WebServer server;
  server.on("/api/rssi fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0881_running ? 1 : 0) + ",\"count\":" +
                    String(m0881_count) + ",\"errors\":" + String(m0881_errors) + "}");
  });
}
