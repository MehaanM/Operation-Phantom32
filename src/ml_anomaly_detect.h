#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ml_anomaly_detect: ML anomaly detection engine for network behaviour
static bool mad_running = false;
static TaskHandle_t mad_task = nullptr;
static uint32_t mad_count = 0;
static uint32_t mad_errors = 0;

static void mad_run(void *) {
  mad_count = 0;
  mad_errors = 0;
  while (mad_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mad_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mad_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mad_start(const String &q) {
  if (mad_running)
    return false;
  mad_running = true;
  xTaskCreate(mad_run, "ml_anomaly_detect", 4096, nullptr, 5, &mad_task);
  return true;
}

static void mad_stop() {
  mad_running = false;
}

static void mad_routes() {
  extern WebServer server;
  server.on("/api/ml anomaly detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ml anomaly detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ml anomaly detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ml anomaly detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ml anomaly detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mad_running ? 1 : 0) + ",\"count\":" + String(mad_count) +
                    ",\"errors\":" + String(mad_errors) + "}");
  });
}
