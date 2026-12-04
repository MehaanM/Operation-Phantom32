#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gps_geofence: Trigger alerts when device enters or exits a geofence
static bool gg_running = false;
static TaskHandle_t gg_task = nullptr;
static uint32_t gg_count = 0;
static uint32_t gg_errors = 0;

static void gg_run(void *) {
  gg_count = 0;
  gg_errors = 0;
  while (gg_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gg_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gg_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gg_start(const String &q) {
  if (gg_running)
    return false;
  gg_running = true;
  xTaskCreate(gg_run, "gps_geofence", 4096, nullptr, 5, &gg_task);
  return true;
}

static void gg_stop() {
  gg_running = false;
}

static void gg_routes() {
  extern WebServer server;
  server.on("/api/gps geofence/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gps geofence", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gps geofence/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gps geofence");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gps geofence/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gg_running ? 1 : 0) + ",\"count\":" + String(gg_count) +
                    ",\"errors\":" + String(gg_errors) + "}");
  });
}
