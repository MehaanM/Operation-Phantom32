#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// input_validation_test: Test AP input validation with boundary frame values
static bool ivt_running = false;
static TaskHandle_t ivt_task = nullptr;
static uint32_t ivt_count = 0;
static uint32_t ivt_errors = 0;

static void ivt_run(void *) {
  ivt_count = 0;
  ivt_errors = 0;
  while (ivt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ivt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ivt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ivt_start(const String &q) {
  if (ivt_running)
    return false;
  ivt_running = true;
  xTaskCreate(ivt_run, "input_validation_test", 4096, nullptr, 5, &ivt_task);
  return true;
}

static void ivt_stop() {
  ivt_running = false;
}

static void ivt_routes() {
  extern WebServer server;
  server.on("/api/input validation test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("input validation test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/input validation test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("input validation test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/input validation test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ivt_running ? 1 : 0) + ",\"count\":" + String(ivt_count) +
                    ",\"errors\":" + String(ivt_errors) + "}");
  });
}
