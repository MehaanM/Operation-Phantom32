#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_handshake: Capture enterprise auth handshakes for offline analysis
static bool eh1_running = false;
static TaskHandle_t eh1_task = nullptr;
static uint32_t eh1_count = 0;
static uint32_t eh1_errors = 0;

static void eh1_run(void *) {
  eh1_count = 0;
  eh1_errors = 0;
  while (eh1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eh1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eh1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eh1_start(const String &q) {
  if (eh1_running)
    return false;
  eh1_running = true;
  xTaskCreate(eh1_run, "enterprise_handshake", 4096, nullptr, 5, &eh1_task);
  return true;
}

static void eh1_stop() {
  eh1_running = false;
}

static void eh1_routes() {
  extern WebServer server;
  server.on("/api/enterprise handshake/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise handshake", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise handshake/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise handshake");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise handshake/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eh1_running ? 1 : 0) + ",\"count\":" + String(eh1_count) +
                    ",\"errors\":" + String(eh1_errors) + "}");
  });
}
