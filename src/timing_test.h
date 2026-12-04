#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// timing_test: Timing accuracy test for injected frame sequences
static bool tt4_running = false;
static TaskHandle_t tt4_task = nullptr;
static uint32_t tt4_count = 0;
static uint32_t tt4_errors = 0;

static void tt4_run(void *) {
  tt4_count = 0;
  tt4_errors = 0;
  while (tt4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tt4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tt4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tt4_start(const String &q) {
  if (tt4_running)
    return false;
  tt4_running = true;
  xTaskCreate(tt4_run, "timing_test", 4096, nullptr, 5, &tt4_task);
  return true;
}

static void tt4_stop() {
  tt4_running = false;
}

static void tt4_routes() {
  extern WebServer server;
  server.on("/api/timing test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("timing test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/timing test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("timing test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/timing test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tt4_running ? 1 : 0) + ",\"count\":" + String(tt4_count) +
                    ",\"errors\":" + String(tt4_errors) + "}");
  });
}
