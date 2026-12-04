#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tdls_spoof: Spoof TDLS teardown frames to disrupt direct links
static bool ts1_running = false;
static TaskHandle_t ts1_task = nullptr;
static uint32_t ts1_count = 0;
static uint32_t ts1_errors = 0;

static void ts1_run(void *) {
  ts1_count = 0;
  ts1_errors = 0;
  while (ts1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ts1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ts1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ts1_start(const String &q) {
  if (ts1_running)
    return false;
  ts1_running = true;
  xTaskCreate(ts1_run, "tdls_spoof", 4096, nullptr, 5, &ts1_task);
  return true;
}

static void ts1_stop() {
  ts1_running = false;
}

static void ts1_routes() {
  extern WebServer server;
  server.on("/api/tdls spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tdls spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tdls spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tdls spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tdls spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ts1_running ? 1 : 0) + ",\"count\":" + String(ts1_count) +
                    ",\"errors\":" + String(ts1_errors) + "}");
  });
}
