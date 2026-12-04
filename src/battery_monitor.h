#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// battery_monitor: Battery voltage monitor with low-battery warning
static bool bm1_running = false;
static TaskHandle_t bm1_task = nullptr;
static uint32_t bm1_count = 0;
static uint32_t bm1_errors = 0;

static void bm1_run(void *) {
  bm1_count = 0;
  bm1_errors = 0;
  while (bm1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bm1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bm1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bm1_start(const String &q) {
  if (bm1_running)
    return false;
  bm1_running = true;
  xTaskCreate(bm1_run, "battery_monitor", 4096, nullptr, 5, &bm1_task);
  return true;
}

static void bm1_stop() {
  bm1_running = false;
}

static void bm1_routes() {
  extern WebServer server;
  server.on("/api/battery monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("battery monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/battery monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("battery monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/battery monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bm1_running ? 1 : 0) + ",\"count\":" + String(bm1_count) +
                    ",\"errors\":" + String(bm1_errors) + "}");
  });
}
