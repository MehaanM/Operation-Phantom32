#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// byod_track: Track BYOD device appearances and movements over time
static bool bt2_running = false;
static TaskHandle_t bt2_task = nullptr;
static uint32_t bt2_count = 0;
static uint32_t bt2_errors = 0;

static void bt2_run(void *) {
  bt2_count = 0;
  bt2_errors = 0;
  while (bt2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bt2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bt2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bt2_start(const String &q) {
  if (bt2_running)
    return false;
  bt2_running = true;
  xTaskCreate(bt2_run, "byod_track", 4096, nullptr, 5, &bt2_task);
  return true;
}

static void bt2_stop() {
  bt2_running = false;
}

static void bt2_routes() {
  extern WebServer server;
  server.on("/api/byod track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("byod track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/byod track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("byod track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/byod track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bt2_running ? 1 : 0) + ",\"count\":" + String(bt2_count) +
                    ",\"errors\":" + String(bt2_errors) + "}");
  });
}
