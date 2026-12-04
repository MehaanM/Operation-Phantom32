#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tsf_spoof: Spoof TSF values in beacon frames to shift AP timing
static bool ts3_running = false;
static TaskHandle_t ts3_task = nullptr;
static uint32_t ts3_count = 0;
static uint32_t ts3_errors = 0;

static void ts3_run(void *) {
  ts3_count = 0;
  ts3_errors = 0;
  while (ts3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ts3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ts3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ts3_start(const String &q) {
  if (ts3_running)
    return false;
  ts3_running = true;
  xTaskCreate(ts3_run, "tsf_spoof", 4096, nullptr, 5, &ts3_task);
  return true;
}

static void ts3_stop() {
  ts3_running = false;
}

static void ts3_routes() {
  extern WebServer server;
  server.on("/api/tsf spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tsf spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tsf spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tsf spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tsf spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ts3_running ? 1 : 0) + ",\"count\":" + String(ts3_count) +
                    ",\"errors\":" + String(ts3_errors) + "}");
  });
}
