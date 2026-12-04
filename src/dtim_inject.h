#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dtim_inject: Inject DTIM period changes to manipulate power-save behavior
static bool di8_running = false;
static TaskHandle_t di8_task = nullptr;
static uint32_t di8_count = 0;
static uint32_t di8_errors = 0;

static void di8_run(void *) {
  di8_count = 0;
  di8_errors = 0;
  while (di8_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di8_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di8_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di8_start(const String &q) {
  if (di8_running)
    return false;
  di8_running = true;
  xTaskCreate(di8_run, "dtim_inject", 4096, nullptr, 5, &di8_task);
  return true;
}

static void di8_stop() {
  di8_running = false;
}

static void di8_routes() {
  extern WebServer server;
  server.on("/api/dtim inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dtim inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dtim inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dtim inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dtim inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di8_running ? 1 : 0) + ",\"count\":" + String(di8_count) +
                    ",\"errors\":" + String(di8_errors) + "}");
  });
}
