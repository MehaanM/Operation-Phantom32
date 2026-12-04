#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rts_cts_timing: Measure RTS/CTS timing for channel contention analysis
static bool rct_running = false;
static TaskHandle_t rct_task = nullptr;
static uint32_t rct_count = 0;
static uint32_t rct_errors = 0;

static void rct_run(void *) {
  rct_count = 0;
  rct_errors = 0;
  while (rct_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rct_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rct_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rct_start(const String &q) {
  if (rct_running)
    return false;
  rct_running = true;
  xTaskCreate(rct_run, "rts_cts_timing", 4096, nullptr, 5, &rct_task);
  return true;
}

static void rct_stop() {
  rct_running = false;
}

static void rct_routes() {
  extern WebServer server;
  server.on("/api/rts cts timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rts cts timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rts cts timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rts cts timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rts cts timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rct_running ? 1 : 0) + ",\"count\":" + String(rct_count) +
                    ",\"errors\":" + String(rct_errors) + "}");
  });
}
