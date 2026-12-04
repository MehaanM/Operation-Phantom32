#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dashboard_realtime: Real-time metrics dashboard streamed over serial
static bool dr2_running = false;
static TaskHandle_t dr2_task = nullptr;
static uint32_t dr2_count = 0;
static uint32_t dr2_errors = 0;

static void dr2_run(void *) {
  dr2_count = 0;
  dr2_errors = 0;
  while (dr2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dr2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dr2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dr2_start(const String &q) {
  if (dr2_running)
    return false;
  dr2_running = true;
  xTaskCreate(dr2_run, "dashboard_realtime", 4096, nullptr, 5, &dr2_task);
  return true;
}

static void dr2_stop() {
  dr2_running = false;
}

static void dr2_routes() {
  extern WebServer server;
  server.on("/api/dashboard realtime/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dashboard realtime", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dashboard realtime/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dashboard realtime");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dashboard realtime/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dr2_running ? 1 : 0) + ",\"count\":" + String(dr2_count) +
                    ",\"errors\":" + String(dr2_errors) + "}");
  });
}
