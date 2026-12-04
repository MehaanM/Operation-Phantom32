#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// action_replay: Replay captured 802.11 action frames
static bool ar2_running = false;
static TaskHandle_t ar2_task = nullptr;
static uint32_t ar2_count = 0;
static uint32_t ar2_errors = 0;

static void ar2_run(void *) {
  ar2_count = 0;
  ar2_errors = 0;
  while (ar2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar2_start(const String &q) {
  if (ar2_running)
    return false;
  ar2_running = true;
  xTaskCreate(ar2_run, "action_replay", 4096, nullptr, 5, &ar2_task);
  return true;
}

static void ar2_stop() {
  ar2_running = false;
}

static void ar2_routes() {
  extern WebServer server;
  server.on("/api/action replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("action replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/action replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("action replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/action replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar2_running ? 1 : 0) + ",\"count\":" + String(ar2_count) +
                    ",\"errors\":" + String(ar2_errors) + "}");
  });
}
