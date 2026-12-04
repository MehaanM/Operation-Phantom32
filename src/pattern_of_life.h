#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pattern_of_life: Build pattern-of-life models for tracked devices
static bool pol_running = false;
static TaskHandle_t pol_task = nullptr;
static uint32_t pol_count = 0;
static uint32_t pol_errors = 0;

static void pol_run(void *) {
  pol_count = 0;
  pol_errors = 0;
  while (pol_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pol_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pol_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pol_start(const String &q) {
  if (pol_running)
    return false;
  pol_running = true;
  xTaskCreate(pol_run, "pattern_of_life", 4096, nullptr, 5, &pol_task);
  return true;
}

static void pol_stop() {
  pol_running = false;
}

static void pol_routes() {
  extern WebServer server;
  server.on("/api/pattern of life/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pattern of life", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pattern of life/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pattern of life");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pattern of life/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pol_running ? 1 : 0) + ",\"count\":" + String(pol_count) +
                    ",\"errors\":" + String(pol_errors) + "}");
  });
}
