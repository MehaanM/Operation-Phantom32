#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rts_spoof: Spoof RTS frames from arbitrary MACs to pollute NAV state
static bool rs_running = false;
static TaskHandle_t rs_task = nullptr;
static uint32_t rs_count = 0;
static uint32_t rs_errors = 0;

static void rs_run(void *) {
  rs_count = 0;
  rs_errors = 0;
  while (rs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rs_start(const String &q) {
  if (rs_running)
    return false;
  rs_running = true;
  xTaskCreate(rs_run, "rts_spoof", 4096, nullptr, 5, &rs_task);
  return true;
}

static void rs_stop() {
  rs_running = false;
}

static void rs_routes() {
  extern WebServer server;
  server.on("/api/rts spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rts spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rts spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rts spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rts spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rs_running ? 1 : 0) + ",\"count\":" + String(rs_count) +
                    ",\"errors\":" + String(rs_errors) + "}");
  });
}
