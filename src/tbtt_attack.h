#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tbtt_attack: Target TBTT (Target Beacon Transmission Time) to miss beacons
static bool ta2_running = false;
static TaskHandle_t ta2_task = nullptr;
static uint32_t ta2_count = 0;
static uint32_t ta2_errors = 0;

static void ta2_run(void *) {
  ta2_count = 0;
  ta2_errors = 0;
  while (ta2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ta2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ta2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ta2_start(const String &q) {
  if (ta2_running)
    return false;
  ta2_running = true;
  xTaskCreate(ta2_run, "tbtt_attack", 4096, nullptr, 5, &ta2_task);
  return true;
}

static void ta2_stop() {
  ta2_running = false;
}

static void ta2_routes() {
  extern WebServer server;
  server.on("/api/tbtt attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tbtt attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tbtt attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tbtt attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tbtt attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ta2_running ? 1 : 0) + ",\"count\":" + String(ta2_count) +
                    ",\"errors\":" + String(ta2_errors) + "}");
  });
}
