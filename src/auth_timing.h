#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_timing: Time authentication responses to infer AP state machine
static bool at_running = false;
static TaskHandle_t at_task = nullptr;
static uint32_t at_count = 0;
static uint32_t at_errors = 0;

static void at_run(void *) {
  at_count = 0;
  at_errors = 0;
  while (at_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at_start(const String &q) {
  if (at_running)
    return false;
  at_running = true;
  xTaskCreate(at_run, "auth_timing", 4096, nullptr, 5, &at_task);
  return true;
}

static void at_stop() {
  at_running = false;
}

static void at_routes() {
  extern WebServer server;
  server.on("/api/auth timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at_running ? 1 : 0) + ",\"count\":" + String(at_count) +
                    ",\"errors\":" + String(at_errors) + "}");
  });
}
