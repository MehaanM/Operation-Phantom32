#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frequency_analysis: Frequency domain analysis of frame transmission patterns
static bool fa_running = false;
static TaskHandle_t fa_task = nullptr;
static uint32_t fa_count = 0;
static uint32_t fa_errors = 0;

static void fa_run(void *) {
  fa_count = 0;
  fa_errors = 0;
  while (fa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fa_start(const String &q) {
  if (fa_running)
    return false;
  fa_running = true;
  xTaskCreate(fa_run, "frequency_analysis", 4096, nullptr, 5, &fa_task);
  return true;
}

static void fa_stop() {
  fa_running = false;
}

static void fa_routes() {
  extern WebServer server;
  server.on("/api/frequency analysis/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frequency analysis", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frequency analysis/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frequency analysis");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frequency analysis/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fa_running ? 1 : 0) + ",\"count\":" + String(fa_count) +
                    ",\"errors\":" + String(fa_errors) + "}");
  });
}
