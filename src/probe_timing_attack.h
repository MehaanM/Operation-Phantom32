#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_timing_attack: Timing-based probe oracle to fingerprint AP firmware version
static bool pta_running = false;
static TaskHandle_t pta_task = nullptr;
static uint32_t pta_count = 0;
static uint32_t pta_errors = 0;

static void pta_run(void *) {
  pta_count = 0;
  pta_errors = 0;
  while (pta_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pta_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pta_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pta_start(const String &q) {
  if (pta_running)
    return false;
  pta_running = true;
  xTaskCreate(pta_run, "probe_timing_attack", 4096, nullptr, 5, &pta_task);
  return true;
}

static void pta_stop() {
  pta_running = false;
}

static void pta_routes() {
  extern WebServer server;
  server.on("/api/probe timing attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe timing attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe timing attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe timing attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe timing attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pta_running ? 1 : 0) + ",\"count\":" + String(pta_count) +
                    ",\"errors\":" + String(pta_errors) + "}");
  });
}
