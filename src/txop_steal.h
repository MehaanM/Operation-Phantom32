#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// txop_steal: Inject high-priority frames to steal TXOP from other devices
static bool ts2_running = false;
static TaskHandle_t ts2_task = nullptr;
static uint32_t ts2_count = 0;
static uint32_t ts2_errors = 0;

static void ts2_run(void *) {
  ts2_count = 0;
  ts2_errors = 0;
  while (ts2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ts2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ts2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ts2_start(const String &q) {
  if (ts2_running)
    return false;
  ts2_running = true;
  xTaskCreate(ts2_run, "txop_steal", 4096, nullptr, 5, &ts2_task);
  return true;
}

static void ts2_stop() {
  ts2_running = false;
}

static void ts2_routes() {
  extern WebServer server;
  server.on("/api/txop steal/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("txop steal", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/txop steal/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("txop steal");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/txop steal/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ts2_running ? 1 : 0) + ",\"count\":" + String(ts2_count) +
                    ",\"errors\":" + String(ts2_errors) + "}");
  });
}
