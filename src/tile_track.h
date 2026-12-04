#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tile_track: Track Tile tracker presence and signal strength
static bool tt1_running = false;
static TaskHandle_t tt1_task = nullptr;
static uint32_t tt1_count = 0;
static uint32_t tt1_errors = 0;

static void tt1_run(void *) {
  tt1_count = 0;
  tt1_errors = 0;
  while (tt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tt1_start(const String &q) {
  if (tt1_running)
    return false;
  tt1_running = true;
  xTaskCreate(tt1_run, "tile_track", 4096, nullptr, 5, &tt1_task);
  return true;
}

static void tt1_stop() {
  tt1_running = false;
}

static void tt1_routes() {
  extern WebServer server;
  server.on("/api/tile track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tile track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tile track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tile track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tile track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tt1_running ? 1 : 0) + ",\"count\":" + String(tt1_count) +
                    ",\"errors\":" + String(tt1_errors) + "}");
  });
}
