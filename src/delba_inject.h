#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// delba_inject: Inject DELBA frames to tear down established block-ack sessions
static bool di1_running = false;
static TaskHandle_t di1_task = nullptr;
static uint32_t di1_count = 0;
static uint32_t di1_errors = 0;

static void di1_run(void *) {
  di1_count = 0;
  di1_errors = 0;
  while (di1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di1_start(const String &q) {
  if (di1_running)
    return false;
  di1_running = true;
  xTaskCreate(di1_run, "delba_inject", 4096, nullptr, 5, &di1_task);
  return true;
}

static void di1_stop() {
  di1_running = false;
}

static void di1_routes() {
  extern WebServer server;
  server.on("/api/delba inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("delba inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/delba inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("delba inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/delba inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di1_running ? 1 : 0) + ",\"count\":" + String(di1_count) +
                    ",\"errors\":" + String(di1_errors) + "}");
  });
}
