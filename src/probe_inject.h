#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_inject: High-rate probe injection to trigger AP firmware edge cases
static bool pi_running = false;
static TaskHandle_t pi_task = nullptr;
static uint32_t pi_count = 0;
static uint32_t pi_errors = 0;

static void pi_run(void *) {
  pi_count = 0;
  pi_errors = 0;
  while (pi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pi_start(const String &q) {
  if (pi_running)
    return false;
  pi_running = true;
  xTaskCreate(pi_run, "probe_inject", 4096, nullptr, 5, &pi_task);
  return true;
}

static void pi_stop() {
  pi_running = false;
}

static void pi_routes() {
  extern WebServer server;
  server.on("/api/probe inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pi_running ? 1 : 0) + ",\"count\":" + String(pi_count) +
                    ",\"errors\":" + String(pi_errors) + "}");
  });
}
