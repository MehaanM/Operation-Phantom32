#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_spoof: Spoof auth frames with arbitrary source MACs
static bool as_running = false;
static TaskHandle_t as_task = nullptr;
static uint32_t as_count = 0;
static uint32_t as_errors = 0;

static void as_run(void *) {
  as_count = 0;
  as_errors = 0;
  while (as_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as_start(const String &q) {
  if (as_running)
    return false;
  as_running = true;
  xTaskCreate(as_run, "auth_spoof", 4096, nullptr, 5, &as_task);
  return true;
}

static void as_stop() {
  as_running = false;
}

static void as_routes() {
  extern WebServer server;
  server.on("/api/auth spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as_running ? 1 : 0) + ",\"count\":" + String(as_count) +
                    ",\"errors\":" + String(as_errors) + "}");
  });
}
