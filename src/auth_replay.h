#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_replay: Replay captured 802.11 authentication frames
static bool ar_running = false;
static TaskHandle_t ar_task = nullptr;
static uint32_t ar_count = 0;
static uint32_t ar_errors = 0;

static void ar_run(void *) {
  ar_count = 0;
  ar_errors = 0;
  while (ar_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar_start(const String &q) {
  if (ar_running)
    return false;
  ar_running = true;
  xTaskCreate(ar_run, "auth_replay", 4096, nullptr, 5, &ar_task);
  return true;
}

static void ar_stop() {
  ar_running = false;
}

static void ar_routes() {
  extern WebServer server;
  server.on("/api/auth replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar_running ? 1 : 0) + ",\"count\":" + String(ar_count) +
                    ",\"errors\":" + String(ar_errors) + "}");
  });
}
