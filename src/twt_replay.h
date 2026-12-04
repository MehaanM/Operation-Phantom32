#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_replay: Replay captured TWT exchanges
static bool tr_running = false;
static TaskHandle_t tr_task = nullptr;
static uint32_t tr_count = 0;
static uint32_t tr_errors = 0;

static void tr_run(void *) {
  tr_count = 0;
  tr_errors = 0;
  while (tr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tr_start(const String &q) {
  if (tr_running)
    return false;
  tr_running = true;
  xTaskCreate(tr_run, "twt_replay", 4096, nullptr, 5, &tr_task);
  return true;
}

static void tr_stop() {
  tr_running = false;
}

static void tr_routes() {
  extern WebServer server;
  server.on("/api/twt replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tr_running ? 1 : 0) + ",\"count\":" + String(tr_count) +
                    ",\"errors\":" + String(tr_errors) + "}");
  });
}
