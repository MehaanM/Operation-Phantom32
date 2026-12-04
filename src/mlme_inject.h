#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mlme_inject: Raw MLME frame injector for custom management payloads
static bool mi1_running = false;
static TaskHandle_t mi1_task = nullptr;
static uint32_t mi1_count = 0;
static uint32_t mi1_errors = 0;

static void mi1_run(void *) {
  mi1_count = 0;
  mi1_errors = 0;
  while (mi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi1_start(const String &q) {
  if (mi1_running)
    return false;
  mi1_running = true;
  xTaskCreate(mi1_run, "mlme_inject", 4096, nullptr, 5, &mi1_task);
  return true;
}

static void mi1_stop() {
  mi1_running = false;
}

static void mi1_routes() {
  extern WebServer server;
  server.on("/api/mlme inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mlme inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mlme inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mlme inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mlme inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi1_running ? 1 : 0) + ",\"count\":" + String(mi1_count) +
                    ",\"errors\":" + String(mi1_errors) + "}");
  });
}
