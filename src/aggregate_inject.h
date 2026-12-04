#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// aggregate_inject: Inject crafted aggregated frames with custom subframe layout
static bool ai3_running = false;
static TaskHandle_t ai3_task = nullptr;
static uint32_t ai3_count = 0;
static uint32_t ai3_errors = 0;

static void ai3_run(void *) {
  ai3_count = 0;
  ai3_errors = 0;
  while (ai3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ai3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ai3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ai3_start(const String &q) {
  if (ai3_running)
    return false;
  ai3_running = true;
  xTaskCreate(ai3_run, "aggregate_inject", 4096, nullptr, 5, &ai3_task);
  return true;
}

static void ai3_stop() {
  ai3_running = false;
}

static void ai3_routes() {
  extern WebServer server;
  server.on("/api/aggregate inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("aggregate inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/aggregate inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("aggregate inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/aggregate inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ai3_running ? 1 : 0) + ",\"count\":" + String(ai3_count) +
                    ",\"errors\":" + String(ai3_errors) + "}");
  });
}
