#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rf_anomaly_detect: Detect anomalous RF emitters not matching known patterns
static bool rad_running = false;
static TaskHandle_t rad_task = nullptr;
static uint32_t rad_count = 0;
static uint32_t rad_errors = 0;

static void rad_run(void *) {
  rad_count = 0;
  rad_errors = 0;
  while (rad_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rad_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rad_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rad_start(const String &q) {
  if (rad_running)
    return false;
  rad_running = true;
  xTaskCreate(rad_run, "rf_anomaly_detect", 4096, nullptr, 5, &rad_task);
  return true;
}

static void rad_stop() {
  rad_running = false;
}

static void rad_routes() {
  extern WebServer server;
  server.on("/api/rf anomaly detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rf anomaly detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rf anomaly detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rf anomaly detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rf anomaly detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rad_running ? 1 : 0) + ",\"count\":" + String(rad_count) +
                    ",\"errors\":" + String(rad_errors) + "}");
  });
}
