#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// behavioral_anomaly: Detect deviations from the established behaviour baseline
static bool ba_running = false;
static TaskHandle_t ba_task = nullptr;
static uint32_t ba_count = 0;
static uint32_t ba_errors = 0;

static void ba_run(void *) {
  ba_count = 0;
  ba_errors = 0;
  while (ba_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ba_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ba_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ba_start(const String &q) {
  if (ba_running)
    return false;
  ba_running = true;
  xTaskCreate(ba_run, "behavioral_anomaly", 4096, nullptr, 5, &ba_task);
  return true;
}

static void ba_stop() {
  ba_running = false;
}

static void ba_routes() {
  extern WebServer server;
  server.on("/api/behavioral anomaly/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("behavioral anomaly", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/behavioral anomaly/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("behavioral anomaly");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/behavioral anomaly/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ba_running ? 1 : 0) + ",\"count\":" + String(ba_count) +
                    ",\"errors\":" + String(ba_errors) + "}");
  });
}
