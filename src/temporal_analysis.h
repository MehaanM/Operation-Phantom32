#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// temporal_analysis: Temporal pattern analysis across captured frame sequences
static bool ta_running = false;
static TaskHandle_t ta_task = nullptr;
static uint32_t ta_count = 0;
static uint32_t ta_errors = 0;

static void ta_run(void *) {
  ta_count = 0;
  ta_errors = 0;
  while (ta_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ta_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ta_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ta_start(const String &q) {
  if (ta_running)
    return false;
  ta_running = true;
  xTaskCreate(ta_run, "temporal_analysis", 4096, nullptr, 5, &ta_task);
  return true;
}

static void ta_stop() {
  ta_running = false;
}

static void ta_routes() {
  extern WebServer server;
  server.on("/api/temporal analysis/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("temporal analysis", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/temporal analysis/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("temporal analysis");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/temporal analysis/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ta_running ? 1 : 0) + ",\"count\":" + String(ta_count) +
                    ",\"errors\":" + String(ta_errors) + "}");
  });
}
