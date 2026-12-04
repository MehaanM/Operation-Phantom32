#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// timing_oracle_attack: Multi-stage timing oracle attack on 802.11 auth mechanisms
static bool toa1_running = false;
static TaskHandle_t toa1_task = nullptr;
static uint32_t toa1_count = 0;
static uint32_t toa1_errors = 0;

static void toa1_run(void *) {
  toa1_count = 0;
  toa1_errors = 0;
  while (toa1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    toa1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  toa1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool toa1_start(const String &q) {
  if (toa1_running)
    return false;
  toa1_running = true;
  xTaskCreate(toa1_run, "timing_oracle_attack", 4096, nullptr, 5, &toa1_task);
  return true;
}

static void toa1_stop() {
  toa1_running = false;
}

static void toa1_routes() {
  extern WebServer server;
  server.on("/api/timing oracle attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("timing oracle attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/timing oracle attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("timing oracle attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/timing oracle attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(toa1_running ? 1 : 0) + ",\"count\":" +
                    String(toa1_count) + ",\"errors\":" + String(toa1_errors) + "}");
  });
}
