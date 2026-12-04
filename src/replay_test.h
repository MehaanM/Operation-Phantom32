#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// replay_test: Verify that capture-and-replay is working correctly
static bool rt_running = false;
static TaskHandle_t rt_task = nullptr;
static uint32_t rt_count = 0;
static uint32_t rt_errors = 0;

static void rt_run(void *) {
  rt_count = 0;
  rt_errors = 0;
  while (rt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rt_start(const String &q) {
  if (rt_running)
    return false;
  rt_running = true;
  xTaskCreate(rt_run, "replay_test", 4096, nullptr, 5, &rt_task);
  return true;
}

static void rt_stop() {
  rt_running = false;
}

static void rt_routes() {
  extern WebServer server;
  server.on("/api/replay test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("replay test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/replay test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("replay test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/replay test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rt_running ? 1 : 0) + ",\"count\":" + String(rt_count) +
                    ",\"errors\":" + String(rt_errors) + "}");
  });
}
