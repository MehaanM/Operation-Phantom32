#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// interference_track: Track intermittent interference sources over time
static bool it1_running = false;
static TaskHandle_t it1_task = nullptr;
static uint32_t it1_count = 0;
static uint32_t it1_errors = 0;

static void it1_run(void *) {
  it1_count = 0;
  it1_errors = 0;
  while (it1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    it1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  it1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool it1_start(const String &q) {
  if (it1_running)
    return false;
  it1_running = true;
  xTaskCreate(it1_run, "interference_track", 4096, nullptr, 5, &it1_task);
  return true;
}

static void it1_stop() {
  it1_running = false;
}

static void it1_routes() {
  extern WebServer server;
  server.on("/api/interference track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("interference track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/interference track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("interference track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/interference track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(it1_running ? 1 : 0) + ",\"count\":" + String(it1_count) +
                    ",\"errors\":" + String(it1_errors) + "}");
  });
}
