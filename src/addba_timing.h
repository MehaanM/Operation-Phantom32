#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// addba_timing: Measure ADDBA negotiation timing for firmware fingerprinting
static bool at3_running = false;
static TaskHandle_t at3_task = nullptr;
static uint32_t at3_count = 0;
static uint32_t at3_errors = 0;

static void at3_run(void *) {
  at3_count = 0;
  at3_errors = 0;
  while (at3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at3_start(const String &q) {
  if (at3_running)
    return false;
  at3_running = true;
  xTaskCreate(at3_run, "addba_timing", 4096, nullptr, 5, &at3_task);
  return true;
}

static void at3_stop() {
  at3_running = false;
}

static void at3_routes() {
  extern WebServer server;
  server.on("/api/addba timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("addba timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/addba timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("addba timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/addba timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at3_running ? 1 : 0) + ",\"count\":" + String(at3_count) +
                    ",\"errors\":" + String(at3_errors) + "}");
  });
}
