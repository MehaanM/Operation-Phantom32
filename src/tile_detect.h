#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tile_detect: Detect Tile tracker advertisements
static bool td_running = false;
static TaskHandle_t td_task = nullptr;
static uint32_t td_count = 0;
static uint32_t td_errors = 0;

static void td_run(void *) {
  td_count = 0;
  td_errors = 0;
  while (td_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    td_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  td_task = nullptr;
  vTaskDelete(nullptr);
}

static bool td_start(const String &q) {
  if (td_running)
    return false;
  td_running = true;
  xTaskCreate(td_run, "tile_detect", 4096, nullptr, 5, &td_task);
  return true;
}

static void td_stop() {
  td_running = false;
}

static void td_routes() {
  extern WebServer server;
  server.on("/api/tile detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tile detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tile detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tile detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tile detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(td_running ? 1 : 0) + ",\"count\":" + String(td_count) +
                    ",\"errors\":" + String(td_errors) + "}");
  });
}
