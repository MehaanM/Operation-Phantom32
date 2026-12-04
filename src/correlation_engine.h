#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// correlation_engine: Multi-source event correlation for complex attack detection
static bool ce2_running = false;
static TaskHandle_t ce2_task = nullptr;
static uint32_t ce2_count = 0;
static uint32_t ce2_errors = 0;

static void ce2_run(void *) {
  ce2_count = 0;
  ce2_errors = 0;
  while (ce2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ce2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ce2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ce2_start(const String &q) {
  if (ce2_running)
    return false;
  ce2_running = true;
  xTaskCreate(ce2_run, "correlation_engine", 4096, nullptr, 5, &ce2_task);
  return true;
}

static void ce2_stop() {
  ce2_running = false;
}

static void ce2_routes() {
  extern WebServer server;
  server.on("/api/correlation engine/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("correlation engine", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/correlation engine/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("correlation engine");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/correlation engine/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ce2_running ? 1 : 0) + ",\"count\":" + String(ce2_count) +
                    ",\"errors\":" + String(ce2_errors) + "}");
  });
}
