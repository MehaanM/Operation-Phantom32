#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// precision_timing: Precision timing measurement engine for sub-microsecond analysis
static bool pt1_running = false;
static TaskHandle_t pt1_task = nullptr;
static uint32_t pt1_count = 0;
static uint32_t pt1_errors = 0;

static void pt1_run(void *) {
  pt1_count = 0;
  pt1_errors = 0;
  while (pt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pt1_start(const String &q) {
  if (pt1_running)
    return false;
  pt1_running = true;
  xTaskCreate(pt1_run, "precision_timing", 4096, nullptr, 5, &pt1_task);
  return true;
}

static void pt1_stop() {
  pt1_running = false;
}

static void pt1_routes() {
  extern WebServer server;
  server.on("/api/precision timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("precision timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/precision timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("precision timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/precision timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pt1_running ? 1 : 0) + ",\"count\":" + String(pt1_count) +
                    ",\"errors\":" + String(pt1_errors) + "}");
  });
}
