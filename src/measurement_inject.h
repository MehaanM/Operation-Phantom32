#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// measurement_inject: Inject radio measurement request action frames
static bool mi_running = false;
static TaskHandle_t mi_task = nullptr;
static uint32_t mi_count = 0;
static uint32_t mi_errors = 0;

static void mi_run(void *) {
  mi_count = 0;
  mi_errors = 0;
  while (mi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi_start(const String &q) {
  if (mi_running)
    return false;
  mi_running = true;
  xTaskCreate(mi_run, "measurement_inject", 4096, nullptr, 5, &mi_task);
  return true;
}

static void mi_stop() {
  mi_running = false;
}

static void mi_routes() {
  extern WebServer server;
  server.on("/api/measurement inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("measurement inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/measurement inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("measurement inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/measurement inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi_running ? 1 : 0) + ",\"count\":" + String(mi_count) +
                    ",\"errors\":" + String(mi_errors) + "}");
  });
}
