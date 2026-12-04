#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ndp_timing: Measure NDP response timing to infer AP firmware version
static bool nt_running = false;
static TaskHandle_t nt_task = nullptr;
static uint32_t nt_count = 0;
static uint32_t nt_errors = 0;

static void nt_run(void *) {
  nt_count = 0;
  nt_errors = 0;
  while (nt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nt_start(const String &q) {
  if (nt_running)
    return false;
  nt_running = true;
  xTaskCreate(nt_run, "ndp_timing", 4096, nullptr, 5, &nt_task);
  return true;
}

static void nt_stop() {
  nt_running = false;
}

static void nt_routes() {
  extern WebServer server;
  server.on("/api/ndp timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ndp timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ndp timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ndp timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ndp timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nt_running ? 1 : 0) + ",\"count\":" + String(nt_count) +
                    ",\"errors\":" + String(nt_errors) + "}");
  });
}
