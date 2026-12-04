#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pspoll_timing: Measure PS-Poll response timing to profile AP firmware
static bool pt_running = false;
static TaskHandle_t pt_task = nullptr;
static uint32_t pt_count = 0;
static uint32_t pt_errors = 0;

static void pt_run(void *) {
  pt_count = 0;
  pt_errors = 0;
  while (pt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pt_start(const String &q) {
  if (pt_running)
    return false;
  pt_running = true;
  xTaskCreate(pt_run, "pspoll_timing", 4096, nullptr, 5, &pt_task);
  return true;
}

static void pt_stop() {
  pt_running = false;
}

static void pt_routes() {
  extern WebServer server;
  server.on("/api/pspoll timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pspoll timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pspoll timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pspoll timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pspoll timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pt_running ? 1 : 0) + ",\"count\":" + String(pt_count) +
                    ",\"errors\":" + String(pt_errors) + "}");
  });
}
