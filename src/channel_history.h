#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_history: Per-channel activity history over configurable time window
static bool ch_running = false;
static TaskHandle_t ch_task = nullptr;
static uint32_t ch_count = 0;
static uint32_t ch_errors = 0;

static void ch_run(void *) {
  ch_count = 0;
  ch_errors = 0;
  while (ch_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ch_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ch_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ch_start(const String &q) {
  if (ch_running)
    return false;
  ch_running = true;
  xTaskCreate(ch_run, "channel_history", 4096, nullptr, 5, &ch_task);
  return true;
}

static void ch_stop() {
  ch_running = false;
}

static void ch_routes() {
  extern WebServer server;
  server.on("/api/channel history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ch_running ? 1 : 0) + ",\"count\":" + String(ch_count) +
                    ",\"errors\":" + String(ch_errors) + "}");
  });
}
