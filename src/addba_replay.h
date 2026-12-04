#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// addba_replay: Replay captured ADDBA request/response exchanges
static bool ar3_running = false;
static TaskHandle_t ar3_task = nullptr;
static uint32_t ar3_count = 0;
static uint32_t ar3_errors = 0;

static void ar3_run(void *) {
  ar3_count = 0;
  ar3_errors = 0;
  while (ar3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar3_start(const String &q) {
  if (ar3_running)
    return false;
  ar3_running = true;
  xTaskCreate(ar3_run, "addba_replay", 4096, nullptr, 5, &ar3_task);
  return true;
}

static void ar3_stop() {
  ar3_running = false;
}

static void ar3_routes() {
  extern WebServer server;
  server.on("/api/addba replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("addba replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/addba replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("addba replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/addba replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar3_running ? 1 : 0) + ",\"count\":" + String(ar3_count) +
                    ",\"errors\":" + String(ar3_errors) + "}");
  });
}
