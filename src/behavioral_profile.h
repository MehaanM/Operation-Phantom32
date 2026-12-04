#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// behavioral_profile: Build detailed behavioural profiles for each observed device
static bool bp_running = false;
static TaskHandle_t bp_task = nullptr;
static uint32_t bp_count = 0;
static uint32_t bp_errors = 0;

static void bp_run(void *) {
  bp_count = 0;
  bp_errors = 0;
  while (bp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bp_start(const String &q) {
  if (bp_running)
    return false;
  bp_running = true;
  xTaskCreate(bp_run, "behavioral_profile", 4096, nullptr, 5, &bp_task);
  return true;
}

static void bp_stop() {
  bp_running = false;
}

static void bp_routes() {
  extern WebServer server;
  server.on("/api/behavioral profile/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("behavioral profile", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/behavioral profile/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("behavioral profile");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/behavioral profile/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bp_running ? 1 : 0) + ",\"count\":" + String(bp_count) +
                    ",\"errors\":" + String(bp_errors) + "}");
  });
}
