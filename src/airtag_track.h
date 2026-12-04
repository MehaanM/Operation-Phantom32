#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// airtag_track: Track AirTag presence and movement over time
static bool at5_running = false;
static TaskHandle_t at5_task = nullptr;
static uint32_t at5_count = 0;
static uint32_t at5_errors = 0;

static void at5_run(void *) {
  at5_count = 0;
  at5_errors = 0;
  while (at5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at5_start(const String &q) {
  if (at5_running)
    return false;
  at5_running = true;
  xTaskCreate(at5_run, "airtag_track", 4096, nullptr, 5, &at5_task);
  return true;
}

static void at5_stop() {
  at5_running = false;
}

static void at5_routes() {
  extern WebServer server;
  server.on("/api/airtag track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("airtag track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/airtag track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("airtag track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/airtag track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at5_running ? 1 : 0) + ",\"count\":" + String(at5_count) +
                    ",\"errors\":" + String(at5_errors) + "}");
  });
}
