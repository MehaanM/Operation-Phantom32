#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// timing_side_channel: Side-channel timing analysis of 802.11 crypto operations
static bool tsc_running = false;
static TaskHandle_t tsc_task = nullptr;
static uint32_t tsc_count = 0;
static uint32_t tsc_errors = 0;

static void tsc_run(void *) {
  tsc_count = 0;
  tsc_errors = 0;
  while (tsc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tsc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tsc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tsc_start(const String &q) {
  if (tsc_running)
    return false;
  tsc_running = true;
  xTaskCreate(tsc_run, "timing_side_channel", 4096, nullptr, 5, &tsc_task);
  return true;
}

static void tsc_stop() {
  tsc_running = false;
}

static void tsc_routes() {
  extern WebServer server;
  server.on("/api/timing side channel/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("timing side channel", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/timing side channel/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("timing side channel");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/timing side channel/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tsc_running ? 1 : 0) + ",\"count\":" + String(tsc_count) +
                    ",\"errors\":" + String(tsc_errors) + "}");
  });
}
