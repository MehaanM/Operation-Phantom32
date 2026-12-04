#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// guard_interval_stats: Track guard interval usage statistics
static bool gis_running = false;
static TaskHandle_t gis_task = nullptr;
static uint32_t gis_count = 0;
static uint32_t gis_errors = 0;

static void gis_run(void *) {
  gis_count = 0;
  gis_errors = 0;
  while (gis_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gis_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gis_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gis_start(const String &q) {
  if (gis_running)
    return false;
  gis_running = true;
  xTaskCreate(gis_run, "guard_interval_stats", 4096, nullptr, 5, &gis_task);
  return true;
}

static void gis_stop() {
  gis_running = false;
}

static void gis_routes() {
  extern WebServer server;
  server.on("/api/guard interval stats/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("guard interval stats", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/guard interval stats/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("guard interval stats");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/guard interval stats/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gis_running ? 1 : 0) + ",\"count\":" + String(gis_count) +
                    ",\"errors\":" + String(gis_errors) + "}");
  });
}
