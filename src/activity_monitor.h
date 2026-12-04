#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// activity_monitor: Monitor device activity patterns over time
static bool am1_running = false;
static TaskHandle_t am1_task = nullptr;
static uint32_t am1_count = 0;
static uint32_t am1_errors = 0;

static void am1_run(void *) {
  am1_count = 0;
  am1_errors = 0;
  while (am1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    am1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  am1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool am1_start(const String &q) {
  if (am1_running)
    return false;
  am1_running = true;
  xTaskCreate(am1_run, "activity_monitor", 4096, nullptr, 5, &am1_task);
  return true;
}

static void am1_stop() {
  am1_running = false;
}

static void am1_routes() {
  extern WebServer server;
  server.on("/api/activity monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("activity monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/activity monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("activity monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/activity monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(am1_running ? 1 : 0) + ",\"count\":" + String(am1_count) +
                    ",\"errors\":" + String(am1_errors) + "}");
  });
}
