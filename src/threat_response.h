#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// threat_response: Automatic threat response based on threat intel matches
static bool tr1_running = false;
static TaskHandle_t tr1_task = nullptr;
static uint32_t tr1_count = 0;
static uint32_t tr1_errors = 0;

static void tr1_run(void *) {
  tr1_count = 0;
  tr1_errors = 0;
  while (tr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tr1_start(const String &q) {
  if (tr1_running)
    return false;
  tr1_running = true;
  xTaskCreate(tr1_run, "threat_response", 4096, nullptr, 5, &tr1_task);
  return true;
}

static void tr1_stop() {
  tr1_running = false;
}

static void tr1_routes() {
  extern WebServer server;
  server.on("/api/threat response/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("threat response", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/threat response/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("threat response");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/threat response/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tr1_running ? 1 : 0) + ",\"count\":" + String(tr1_count) +
                    ",\"errors\":" + String(tr1_errors) + "}");
  });
}
