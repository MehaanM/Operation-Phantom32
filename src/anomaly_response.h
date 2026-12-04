#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// anomaly_response: Automatic response engine for detected anomalies
static bool ar5_running = false;
static TaskHandle_t ar5_task = nullptr;
static uint32_t ar5_count = 0;
static uint32_t ar5_errors = 0;

static void ar5_run(void *) {
  ar5_count = 0;
  ar5_errors = 0;
  while (ar5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar5_start(const String &q) {
  if (ar5_running)
    return false;
  ar5_running = true;
  xTaskCreate(ar5_run, "anomaly_response", 4096, nullptr, 5, &ar5_task);
  return true;
}

static void ar5_stop() {
  ar5_running = false;
}

static void ar5_routes() {
  extern WebServer server;
  server.on("/api/anomaly response/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("anomaly response", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/anomaly response/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("anomaly response");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/anomaly response/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar5_running ? 1 : 0) + ",\"count\":" + String(ar5_count) +
                    ",\"errors\":" + String(ar5_errors) + "}");
  });
}
