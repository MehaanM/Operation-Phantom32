#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// toa_estimator: Time-of-Arrival estimator using FTM timestamps
static bool te1_running = false;
static TaskHandle_t te1_task = nullptr;
static uint32_t te1_count = 0;
static uint32_t te1_errors = 0;

static void te1_run(void *) {
  te1_count = 0;
  te1_errors = 0;
  while (te1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    te1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  te1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool te1_start(const String &q) {
  if (te1_running)
    return false;
  te1_running = true;
  xTaskCreate(te1_run, "toa_estimator", 4096, nullptr, 5, &te1_task);
  return true;
}

static void te1_stop() {
  te1_running = false;
}

static void te1_routes() {
  extern WebServer server;
  server.on("/api/toa estimator/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("toa estimator", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/toa estimator/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("toa estimator");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/toa estimator/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(te1_running ? 1 : 0) + ",\"count\":" + String(te1_count) +
                    ",\"errors\":" + String(te1_errors) + "}");
  });
}
