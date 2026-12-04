#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// noise_temporal: Track noise floor variations over time
static bool nt1_running = false;
static TaskHandle_t nt1_task = nullptr;
static uint32_t nt1_count = 0;
static uint32_t nt1_errors = 0;

static void nt1_run(void *) {
  nt1_count = 0;
  nt1_errors = 0;
  while (nt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nt1_start(const String &q) {
  if (nt1_running)
    return false;
  nt1_running = true;
  xTaskCreate(nt1_run, "noise_temporal", 4096, nullptr, 5, &nt1_task);
  return true;
}

static void nt1_stop() {
  nt1_running = false;
}

static void nt1_routes() {
  extern WebServer server;
  server.on("/api/noise temporal/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("noise temporal", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/noise temporal/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("noise temporal");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/noise temporal/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nt1_running ? 1 : 0) + ",\"count\":" + String(nt1_count) +
                    ",\"errors\":" + String(nt1_errors) + "}");
  });
}
