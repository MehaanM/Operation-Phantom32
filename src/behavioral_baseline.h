#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// behavioral_baseline: Establish a network behaviour baseline for anomaly detection
static bool bb_running = false;
static TaskHandle_t bb_task = nullptr;
static uint32_t bb_count = 0;
static uint32_t bb_errors = 0;

static void bb_run(void *) {
  bb_count = 0;
  bb_errors = 0;
  while (bb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bb_start(const String &q) {
  if (bb_running)
    return false;
  bb_running = true;
  xTaskCreate(bb_run, "behavioral_baseline", 4096, nullptr, 5, &bb_task);
  return true;
}

static void bb_stop() {
  bb_running = false;
}

static void bb_routes() {
  extern WebServer server;
  server.on("/api/behavioral baseline/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("behavioral baseline", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/behavioral baseline/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("behavioral baseline");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/behavioral baseline/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bb_running ? 1 : 0) + ",\"count\":" + String(bb_count) +
                    ",\"errors\":" + String(bb_errors) + "}");
  });
}
