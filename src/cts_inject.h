#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cts_inject: Inject CTS frames with long Duration to freeze other devices
static bool ci_running = false;
static TaskHandle_t ci_task = nullptr;
static uint32_t ci_count = 0;
static uint32_t ci_errors = 0;

static void ci_run(void *) {
  ci_count = 0;
  ci_errors = 0;
  while (ci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ci_start(const String &q) {
  if (ci_running)
    return false;
  ci_running = true;
  xTaskCreate(ci_run, "cts_inject", 4096, nullptr, 5, &ci_task);
  return true;
}

static void ci_stop() {
  ci_running = false;
}

static void ci_routes() {
  extern WebServer server;
  server.on("/api/cts inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cts inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cts inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cts inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cts inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ci_running ? 1 : 0) + ",\"count\":" + String(ci_count) +
                    ",\"errors\":" + String(ci_errors) + "}");
  });
}
