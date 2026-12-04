#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rts_cts_inject: Inject RTS/CTS exchanges to seize channel access
static bool rci1_running = false;
static TaskHandle_t rci1_task = nullptr;
static uint32_t rci1_count = 0;
static uint32_t rci1_errors = 0;

static void rci1_run(void *) {
  rci1_count = 0;
  rci1_errors = 0;
  while (rci1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rci1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rci1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rci1_start(const String &q) {
  if (rci1_running)
    return false;
  rci1_running = true;
  xTaskCreate(rci1_run, "rts_cts_inject", 4096, nullptr, 5, &rci1_task);
  return true;
}

static void rci1_stop() {
  rci1_running = false;
}

static void rci1_routes() {
  extern WebServer server;
  server.on("/api/rts cts inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rts cts inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rts cts inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rts cts inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rts cts inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rci1_running ? 1 : 0) + ",\"count\":" +
                    String(rci1_count) + ",\"errors\":" + String(rci1_errors) + "}");
  });
}
