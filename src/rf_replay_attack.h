#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rf_replay_attack: RF signal replay at the hardware level via GPIO/RF chip
static bool rra_running = false;
static TaskHandle_t rra_task = nullptr;
static uint32_t rra_count = 0;
static uint32_t rra_errors = 0;

static void rra_run(void *) {
  rra_count = 0;
  rra_errors = 0;
  while (rra_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rra_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rra_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rra_start(const String &q) {
  if (rra_running)
    return false;
  rra_running = true;
  xTaskCreate(rra_run, "rf_replay_attack", 4096, nullptr, 5, &rra_task);
  return true;
}

static void rra_stop() {
  rra_running = false;
}

static void rra_routes() {
  extern WebServer server;
  server.on("/api/rf replay attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rf replay attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rf replay attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rf replay attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rf replay attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rra_running ? 1 : 0) + ",\"count\":" + String(rra_count) +
                    ",\"errors\":" + String(rra_errors) + "}");
  });
}
