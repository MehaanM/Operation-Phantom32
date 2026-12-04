#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ofdm_pilot_track: Track OFDM pilot subcarrier phase rotation
static bool opt_running = false;
static TaskHandle_t opt_task = nullptr;
static uint32_t opt_count = 0;
static uint32_t opt_errors = 0;

static void opt_run(void *) {
  opt_count = 0;
  opt_errors = 0;
  while (opt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    opt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  opt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool opt_start(const String &q) {
  if (opt_running)
    return false;
  opt_running = true;
  xTaskCreate(opt_run, "ofdm_pilot_track", 4096, nullptr, 5, &opt_task);
  return true;
}

static void opt_stop() {
  opt_running = false;
}

static void opt_routes() {
  extern WebServer server;
  server.on("/api/ofdm pilot track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ofdm pilot track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ofdm pilot track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ofdm pilot track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ofdm pilot track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(opt_running ? 1 : 0) + ",\"count\":" + String(opt_count) +
                    ",\"errors\":" + String(opt_errors) + "}");
  });
}
