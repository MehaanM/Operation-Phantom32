#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// intel_fusion: Fuse intelligence from all active modules into one feed
static bool if2_running = false;
static TaskHandle_t if2_task = nullptr;
static uint32_t if2_count = 0;
static uint32_t if2_errors = 0;

static void if2_run(void *) {
  if2_count = 0;
  if2_errors = 0;
  while (if2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    if2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  if2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool if2_start(const String &q) {
  if (if2_running)
    return false;
  if2_running = true;
  xTaskCreate(if2_run, "intel_fusion", 4096, nullptr, 5, &if2_task);
  return true;
}

static void if2_stop() {
  if2_running = false;
}

static void if2_routes() {
  extern WebServer server;
  server.on("/api/intel fusion/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("intel fusion", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/intel fusion/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("intel fusion");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/intel fusion/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(if2_running ? 1 : 0) + ",\"count\":" + String(if2_count) +
                    ",\"errors\":" + String(if2_errors) + "}");
  });
}
