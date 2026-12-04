#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// time_correlation: Correlate events across multiple captures by timestamp
static bool tc_running = false;
static TaskHandle_t tc_task = nullptr;
static uint32_t tc_count = 0;
static uint32_t tc_errors = 0;

static void tc_run(void *) {
  tc_count = 0;
  tc_errors = 0;
  while (tc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tc_start(const String &q) {
  if (tc_running)
    return false;
  tc_running = true;
  xTaskCreate(tc_run, "time_correlation", 4096, nullptr, 5, &tc_task);
  return true;
}

static void tc_stop() {
  tc_running = false;
}

static void tc_routes() {
  extern WebServer server;
  server.on("/api/time correlation/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("time correlation", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/time correlation/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("time correlation");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/time correlation/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tc_running ? 1 : 0) + ",\"count\":" + String(tc_count) +
                    ",\"errors\":" + String(tc_errors) + "}");
  });
}
