#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spectrum_history: Historical spectrum data with time-stamped RSSI snapshots
static bool sh1_running = false;
static TaskHandle_t sh1_task = nullptr;
static uint32_t sh1_count = 0;
static uint32_t sh1_errors = 0;

static void sh1_run(void *) {
  sh1_count = 0;
  sh1_errors = 0;
  while (sh1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sh1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sh1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sh1_start(const String &q) {
  if (sh1_running)
    return false;
  sh1_running = true;
  xTaskCreate(sh1_run, "spectrum_history", 4096, nullptr, 5, &sh1_task);
  return true;
}

static void sh1_stop() {
  sh1_running = false;
}

static void sh1_routes() {
  extern WebServer server;
  server.on("/api/spectrum history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spectrum history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spectrum history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spectrum history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spectrum history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sh1_running ? 1 : 0) + ",\"count\":" + String(sh1_count) +
                    ",\"errors\":" + String(sh1_errors) + "}");
  });
}
