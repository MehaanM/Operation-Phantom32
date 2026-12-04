#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// aoa_estimator: Angle-of-Arrival estimator using CTE measurements
static bool ae1_running = false;
static TaskHandle_t ae1_task = nullptr;
static uint32_t ae1_count = 0;
static uint32_t ae1_errors = 0;

static void ae1_run(void *) {
  ae1_count = 0;
  ae1_errors = 0;
  while (ae1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ae1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ae1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ae1_start(const String &q) {
  if (ae1_running)
    return false;
  ae1_running = true;
  xTaskCreate(ae1_run, "aoa_estimator", 4096, nullptr, 5, &ae1_task);
  return true;
}

static void ae1_stop() {
  ae1_running = false;
}

static void ae1_routes() {
  extern WebServer server;
  server.on("/api/aoa estimator/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("aoa estimator", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/aoa estimator/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("aoa estimator");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/aoa estimator/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ae1_running ? 1 : 0) + ",\"count\":" + String(ae1_count) +
                    ",\"errors\":" + String(ae1_errors) + "}");
  });
}
