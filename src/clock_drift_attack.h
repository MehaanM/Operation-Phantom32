#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// clock_drift_attack: Exploit clock drift in AP TSF to cause beacon misalignment
static bool cda_running = false;
static TaskHandle_t cda_task = nullptr;
static uint32_t cda_count = 0;
static uint32_t cda_errors = 0;

static void cda_run(void *) {
  cda_count = 0;
  cda_errors = 0;
  while (cda_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cda_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cda_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cda_start(const String &q) {
  if (cda_running)
    return false;
  cda_running = true;
  xTaskCreate(cda_run, "clock_drift_attack", 4096, nullptr, 5, &cda_task);
  return true;
}

static void cda_stop() {
  cda_running = false;
}

static void cda_routes() {
  extern WebServer server;
  server.on("/api/clock drift attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("clock drift attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/clock drift attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("clock drift attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/clock drift attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cda_running ? 1 : 0) + ",\"count\":" + String(cda_count) +
                    ",\"errors\":" + String(cda_errors) + "}");
  });
}
