#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// steer_inject: Inject steering trigger frames to redirect client roaming
static bool si1_running = false;
static TaskHandle_t si1_task = nullptr;
static uint32_t si1_count = 0;
static uint32_t si1_errors = 0;

static void si1_run(void *) {
  si1_count = 0;
  si1_errors = 0;
  while (si1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    si1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  si1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool si1_start(const String &q) {
  if (si1_running)
    return false;
  si1_running = true;
  xTaskCreate(si1_run, "steer_inject", 4096, nullptr, 5, &si1_task);
  return true;
}

static void si1_stop() {
  si1_running = false;
}

static void si1_routes() {
  extern WebServer server;
  server.on("/api/steer inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("steer inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/steer inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("steer inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/steer inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(si1_running ? 1 : 0) + ",\"count\":" + String(si1_count) +
                    ",\"errors\":" + String(si1_errors) + "}");
  });
}
