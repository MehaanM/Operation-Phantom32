#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gps_tracker: GPS module integration for location tagging of captures
static bool gt_running = false;
static TaskHandle_t gt_task = nullptr;
static uint32_t gt_count = 0;
static uint32_t gt_errors = 0;

static void gt_run(void *) {
  gt_count = 0;
  gt_errors = 0;
  while (gt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gt_start(const String &q) {
  if (gt_running)
    return false;
  gt_running = true;
  xTaskCreate(gt_run, "gps_tracker", 4096, nullptr, 5, &gt_task);
  return true;
}

static void gt_stop() {
  gt_running = false;
}

static void gt_routes() {
  extern WebServer server;
  server.on("/api/gps tracker/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gps tracker", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gps tracker/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gps tracker");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gps tracker/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gt_running ? 1 : 0) + ",\"count\":" + String(gt_count) +
                    ",\"errors\":" + String(gt_errors) + "}");
  });
}
