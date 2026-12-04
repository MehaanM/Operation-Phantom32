#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// can_inject: Inject CAN frames with arbitrary IDs and data
static bool ci3_running = false;
static TaskHandle_t ci3_task = nullptr;
static uint32_t ci3_count = 0;
static uint32_t ci3_errors = 0;

static void ci3_run(void *) {
  ci3_count = 0;
  ci3_errors = 0;
  while (ci3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ci3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ci3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ci3_start(const String &q) {
  if (ci3_running)
    return false;
  ci3_running = true;
  xTaskCreate(ci3_run, "can_inject", 4096, nullptr, 5, &ci3_task);
  return true;
}

static void ci3_stop() {
  ci3_running = false;
}

static void ci3_routes() {
  extern WebServer server;
  server.on("/api/can inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("can inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/can inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("can inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/can inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ci3_running ? 1 : 0) + ",\"count\":" + String(ci3_count) +
                    ",\"errors\":" + String(ci3_errors) + "}");
  });
}
