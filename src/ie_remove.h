#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_remove: Strip specific IEs from captured beacons before replay
static bool ir1_running = false;
static TaskHandle_t ir1_task = nullptr;
static uint32_t ir1_count = 0;
static uint32_t ir1_errors = 0;

static void ir1_run(void *) {
  ir1_count = 0;
  ir1_errors = 0;
  while (ir1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ir1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ir1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ir1_start(const String &q) {
  if (ir1_running)
    return false;
  ir1_running = true;
  xTaskCreate(ir1_run, "ie_remove", 4096, nullptr, 5, &ir1_task);
  return true;
}

static void ir1_stop() {
  ir1_running = false;
}

static void ir1_routes() {
  extern WebServer server;
  server.on("/api/ie remove/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie remove", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie remove/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie remove");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie remove/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ir1_running ? 1 : 0) + ",\"count\":" + String(ir1_count) +
                    ",\"errors\":" + String(ir1_errors) + "}");
  });
}
