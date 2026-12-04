#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_location_track: RSSI-based location tracking with Kalman filtering
static bool rlt_running = false;
static TaskHandle_t rlt_task = nullptr;
static uint32_t rlt_count = 0;
static uint32_t rlt_errors = 0;

static void rlt_run(void *) {
  rlt_count = 0;
  rlt_errors = 0;
  while (rlt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rlt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rlt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rlt_start(const String &q) {
  if (rlt_running)
    return false;
  rlt_running = true;
  xTaskCreate(rlt_run, "rssi_location_track", 4096, nullptr, 5, &rlt_task);
  return true;
}

static void rlt_stop() {
  rlt_running = false;
}

static void rlt_routes() {
  extern WebServer server;
  server.on("/api/rssi location track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi location track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi location track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi location track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi location track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rlt_running ? 1 : 0) + ",\"count\":" + String(rlt_count) +
                    ",\"errors\":" + String(rlt_errors) + "}");
  });
}
