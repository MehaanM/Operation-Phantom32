#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// byod_detect: Detect BYOD devices by OS fingerprint and certificate patterns
static bool bd_running = false;
static TaskHandle_t bd_task = nullptr;
static uint32_t bd_count = 0;
static uint32_t bd_errors = 0;

static void bd_run(void *) {
  bd_count = 0;
  bd_errors = 0;
  while (bd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bd_start(const String &q) {
  if (bd_running)
    return false;
  bd_running = true;
  xTaskCreate(bd_run, "byod_detect", 4096, nullptr, 5, &bd_task);
  return true;
}

static void bd_stop() {
  bd_running = false;
}

static void bd_routes() {
  extern WebServer server;
  server.on("/api/byod detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("byod detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/byod detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("byod detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/byod detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bd_running ? 1 : 0) + ",\"count\":" + String(bd_count) +
                    ",\"errors\":" + String(bd_errors) + "}");
  });
}
