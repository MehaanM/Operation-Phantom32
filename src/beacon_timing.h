#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_timing: Precision beacon timing analysis and interval jitter injection
static bool bt_running = false;
static TaskHandle_t bt_task = nullptr;
static uint32_t bt_count = 0;
static uint32_t bt_errors = 0;

static void bt_run(void *) {
  bt_count = 0;
  bt_errors = 0;
  while (bt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bt_start(const String &q) {
  if (bt_running)
    return false;
  bt_running = true;
  xTaskCreate(bt_run, "beacon_timing", 4096, nullptr, 5, &bt_task);
  return true;
}

static void bt_stop() {
  bt_running = false;
}

static void bt_routes() {
  extern WebServer server;
  server.on("/api/beacon timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bt_running ? 1 : 0) + ",\"count\":" + String(bt_count) +
                    ",\"errors\":" + String(bt_errors) + "}");
  });
}
