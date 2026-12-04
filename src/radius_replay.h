#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// radius_replay: Replay captured RADIUS authentication exchanges
static bool rr_running = false;
static TaskHandle_t rr_task = nullptr;
static uint32_t rr_count = 0;
static uint32_t rr_errors = 0;

static void rr_run(void *) {
  rr_count = 0;
  rr_errors = 0;
  while (rr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rr_start(const String &q) {
  if (rr_running)
    return false;
  rr_running = true;
  xTaskCreate(rr_run, "radius_replay", 4096, nullptr, 5, &rr_task);
  return true;
}

static void rr_stop() {
  rr_running = false;
}

static void rr_routes() {
  extern WebServer server;
  server.on("/api/radius replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("radius replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/radius replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("radius replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/radius replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rr_running ? 1 : 0) + ",\"count\":" + String(rr_count) +
                    ",\"errors\":" + String(rr_errors) + "}");
  });
}
