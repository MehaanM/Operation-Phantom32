#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// assoc_timing: Measure association response latency for AP profiling
static bool at1_running = false;
static TaskHandle_t at1_task = nullptr;
static uint32_t at1_count = 0;
static uint32_t at1_errors = 0;

static void at1_run(void *) {
  at1_count = 0;
  at1_errors = 0;
  while (at1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at1_start(const String &q) {
  if (at1_running)
    return false;
  at1_running = true;
  xTaskCreate(at1_run, "assoc_timing", 4096, nullptr, 5, &at1_task);
  return true;
}

static void at1_stop() {
  at1_running = false;
}

static void at1_routes() {
  extern WebServer server;
  server.on("/api/assoc timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("assoc timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/assoc timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("assoc timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/assoc timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at1_running ? 1 : 0) + ",\"count\":" + String(at1_count) +
                    ",\"errors\":" + String(at1_errors) + "}");
  });
}
