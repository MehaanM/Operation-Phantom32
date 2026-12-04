#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// assoc_replay: Replay captured association exchanges
static bool ar1_running = false;
static TaskHandle_t ar1_task = nullptr;
static uint32_t ar1_count = 0;
static uint32_t ar1_errors = 0;

static void ar1_run(void *) {
  ar1_count = 0;
  ar1_errors = 0;
  while (ar1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar1_start(const String &q) {
  if (ar1_running)
    return false;
  ar1_running = true;
  xTaskCreate(ar1_run, "assoc_replay", 4096, nullptr, 5, &ar1_task);
  return true;
}

static void ar1_stop() {
  ar1_running = false;
}

static void ar1_routes() {
  extern WebServer server;
  server.on("/api/assoc replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("assoc replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/assoc replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("assoc replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/assoc replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar1_running ? 1 : 0) + ",\"count\":" + String(ar1_count) +
                    ",\"errors\":" + String(ar1_errors) + "}");
  });
}
