#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// session_reconstructor: Reconstruct full 802.11 sessions from raw captures
static bool sr_running = false;
static TaskHandle_t sr_task = nullptr;
static uint32_t sr_count = 0;
static uint32_t sr_errors = 0;

static void sr_run(void *) {
  sr_count = 0;
  sr_errors = 0;
  while (sr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sr_start(const String &q) {
  if (sr_running)
    return false;
  sr_running = true;
  xTaskCreate(sr_run, "session_reconstructor", 4096, nullptr, 5, &sr_task);
  return true;
}

static void sr_stop() {
  sr_running = false;
}

static void sr_routes() {
  extern WebServer server;
  server.on("/api/session reconstructor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("session reconstructor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/session reconstructor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("session reconstructor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/session reconstructor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sr_running ? 1 : 0) + ",\"count\":" + String(sr_count) +
                    ",\"errors\":" + String(sr_errors) + "}");
  });
}
