#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// memory_exhaustion_test: Test AP memory exhaustion via high-rate association flood
static bool met_running = false;
static TaskHandle_t met_task = nullptr;
static uint32_t met_count = 0;
static uint32_t met_errors = 0;

static void met_run(void *) {
  met_count = 0;
  met_errors = 0;
  while (met_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    met_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  met_task = nullptr;
  vTaskDelete(nullptr);
}

static bool met_start(const String &q) {
  if (met_running)
    return false;
  met_running = true;
  xTaskCreate(met_run, "memory_exhaustion_test", 4096, nullptr, 5, &met_task);
  return true;
}

static void met_stop() {
  met_running = false;
}

static void met_routes() {
  extern WebServer server;
  server.on("/api/memory exhaustion test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("memory exhaustion test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/memory exhaustion test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("memory exhaustion test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/memory exhaustion test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(met_running ? 1 : 0) + ",\"count\":" + String(met_count) +
                    ",\"errors\":" + String(met_errors) + "}");
  });
}
