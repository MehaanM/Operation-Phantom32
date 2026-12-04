#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dpp_replay: Replay captured DPP exchanges
static bool dr_running = false;
static TaskHandle_t dr_task = nullptr;
static uint32_t dr_count = 0;
static uint32_t dr_errors = 0;

static void dr_run(void *) {
  dr_count = 0;
  dr_errors = 0;
  while (dr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dr_start(const String &q) {
  if (dr_running)
    return false;
  dr_running = true;
  xTaskCreate(dr_run, "dpp_replay", 4096, nullptr, 5, &dr_task);
  return true;
}

static void dr_stop() {
  dr_running = false;
}

static void dr_routes() {
  extern WebServer server;
  server.on("/api/dpp replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dpp replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dpp replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dpp replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dpp replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dr_running ? 1 : 0) + ",\"count\":" + String(dr_count) +
                    ",\"errors\":" + String(dr_errors) + "}");
  });
}
