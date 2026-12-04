#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// audit_trail: Immutable audit trail of all module start/stop events
static bool at4_running = false;
static TaskHandle_t at4_task = nullptr;
static uint32_t at4_count = 0;
static uint32_t at4_errors = 0;

static void at4_run(void *) {
  at4_count = 0;
  at4_errors = 0;
  while (at4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at4_start(const String &q) {
  if (at4_running)
    return false;
  at4_running = true;
  xTaskCreate(at4_run, "audit_trail", 4096, nullptr, 5, &at4_task);
  return true;
}

static void at4_stop() {
  at4_running = false;
}

static void at4_routes() {
  extern WebServer server;
  server.on("/api/audit trail/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("audit trail", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/audit trail/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("audit trail");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/audit trail/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at4_running ? 1 : 0) + ",\"count\":" + String(at4_count) +
                    ",\"errors\":" + String(at4_errors) + "}");
  });
}
