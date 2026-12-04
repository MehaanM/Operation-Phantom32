#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spatial_stream_track: Track spatial stream count changes per link
static bool sst1_running = false;
static TaskHandle_t sst1_task = nullptr;
static uint32_t sst1_count = 0;
static uint32_t sst1_errors = 0;

static void sst1_run(void *) {
  sst1_count = 0;
  sst1_errors = 0;
  while (sst1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sst1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sst1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sst1_start(const String &q) {
  if (sst1_running)
    return false;
  sst1_running = true;
  xTaskCreate(sst1_run, "spatial_stream_track", 4096, nullptr, 5, &sst1_task);
  return true;
}

static void sst1_stop() {
  sst1_running = false;
}

static void sst1_routes() {
  extern WebServer server;
  server.on("/api/spatial stream track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spatial stream track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spatial stream track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spatial stream track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spatial stream track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sst1_running ? 1 : 0) + ",\"count\":" +
                    String(sst1_count) + ",\"errors\":" + String(sst1_errors) + "}");
  });
}
