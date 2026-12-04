#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// radius_inject: Inject RADIUS Access-Request frames to test AAA infrastructure
static bool ri_running = false;
static TaskHandle_t ri_task = nullptr;
static uint32_t ri_count = 0;
static uint32_t ri_errors = 0;

static void ri_run(void *) {
  ri_count = 0;
  ri_errors = 0;
  while (ri_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ri_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ri_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ri_start(const String &q) {
  if (ri_running)
    return false;
  ri_running = true;
  xTaskCreate(ri_run, "radius_inject", 4096, nullptr, 5, &ri_task);
  return true;
}

static void ri_stop() {
  ri_running = false;
}

static void ri_routes() {
  extern WebServer server;
  server.on("/api/radius inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("radius inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/radius inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("radius inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/radius inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ri_running ? 1 : 0) + ",\"count\":" + String(ri_count) +
                    ",\"errors\":" + String(ri_errors) + "}");
  });
}
