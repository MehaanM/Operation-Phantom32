#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// schedule_scan: Schedule periodic network scans
static bool ss2_running = false;
static TaskHandle_t ss2_task = nullptr;
static uint32_t ss2_count = 0;
static uint32_t ss2_errors = 0;

static void ss2_run(void *) {
  ss2_count = 0;
  ss2_errors = 0;
  while (ss2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ss2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ss2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ss2_start(const String &q) {
  if (ss2_running)
    return false;
  ss2_running = true;
  xTaskCreate(ss2_run, "schedule_scan", 4096, nullptr, 5, &ss2_task);
  return true;
}

static void ss2_stop() {
  ss2_running = false;
}

static void ss2_routes() {
  extern WebServer server;
  server.on("/api/schedule scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("schedule scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/schedule scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("schedule scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/schedule scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ss2_running ? 1 : 0) + ",\"count\":" + String(ss2_count) +
                    ",\"errors\":" + String(ss2_errors) + "}");
  });
}
