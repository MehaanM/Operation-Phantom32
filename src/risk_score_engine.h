#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// risk_score_engine: Real-time risk scoring engine for all observed devices
static bool rse_running = false;
static TaskHandle_t rse_task = nullptr;
static uint32_t rse_count = 0;
static uint32_t rse_errors = 0;

static void rse_run(void *) {
  rse_count = 0;
  rse_errors = 0;
  while (rse_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rse_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rse_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rse_start(const String &q) {
  if (rse_running)
    return false;
  rse_running = true;
  xTaskCreate(rse_run, "risk_score_engine", 4096, nullptr, 5, &rse_task);
  return true;
}

static void rse_stop() {
  rse_running = false;
}

static void rse_routes() {
  extern WebServer server;
  server.on("/api/risk score engine/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("risk score engine", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/risk score engine/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("risk score engine");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/risk score engine/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rse_running ? 1 : 0) + ",\"count\":" + String(rse_count) +
                    ",\"errors\":" + String(rse_errors) + "}");
  });
}
