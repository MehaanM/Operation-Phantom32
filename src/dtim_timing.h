#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dtim_timing: Measure DTIM delivery timing for firmware fingerprinting
static bool dt1_running = false;
static TaskHandle_t dt1_task = nullptr;
static uint32_t dt1_count = 0;
static uint32_t dt1_errors = 0;

static void dt1_run(void *) {
  dt1_count = 0;
  dt1_errors = 0;
  while (dt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dt1_start(const String &q) {
  if (dt1_running)
    return false;
  dt1_running = true;
  xTaskCreate(dt1_run, "dtim_timing", 4096, nullptr, 5, &dt1_task);
  return true;
}

static void dt1_stop() {
  dt1_running = false;
}

static void dt1_routes() {
  extern WebServer server;
  server.on("/api/dtim timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dtim timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dtim timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dtim timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dtim timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dt1_running ? 1 : 0) + ",\"count\":" + String(dt1_count) +
                    ",\"errors\":" + String(dt1_errors) + "}");
  });
}
