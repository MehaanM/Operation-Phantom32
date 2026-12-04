#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fils_replay: Replay captured FILS authentication exchanges
static bool fr_running = false;
static TaskHandle_t fr_task = nullptr;
static uint32_t fr_count = 0;
static uint32_t fr_errors = 0;

static void fr_run(void *) {
  fr_count = 0;
  fr_errors = 0;
  while (fr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fr_start(const String &q) {
  if (fr_running)
    return false;
  fr_running = true;
  xTaskCreate(fr_run, "fils_replay", 4096, nullptr, 5, &fr_task);
  return true;
}

static void fr_stop() {
  fr_running = false;
}

static void fr_routes() {
  extern WebServer server;
  server.on("/api/fils replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fils replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fils replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fils replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fr_running ? 1 : 0) + ",\"count\":" + String(fr_count) +
                    ",\"errors\":" + String(fr_errors) + "}");
  });
}
