#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// action_timing: Time action frame ACK responses for AP capability fingerprinting
static bool at2_running = false;
static TaskHandle_t at2_task = nullptr;
static uint32_t at2_count = 0;
static uint32_t at2_errors = 0;

static void at2_run(void *) {
  at2_count = 0;
  at2_errors = 0;
  while (at2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at2_start(const String &q) {
  if (at2_running)
    return false;
  at2_running = true;
  xTaskCreate(at2_run, "action_timing", 4096, nullptr, 5, &at2_task);
  return true;
}

static void at2_stop() {
  at2_running = false;
}

static void at2_routes() {
  extern WebServer server;
  server.on("/api/action timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("action timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/action timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("action timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/action timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at2_running ? 1 : 0) + ",\"count\":" + String(at2_count) +
                    ",\"errors\":" + String(at2_errors) + "}");
  });
}
