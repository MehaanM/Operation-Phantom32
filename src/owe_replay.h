#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// owe_replay: Replay captured OWE handshakes
static bool or_running = false;
static TaskHandle_t or_task = nullptr;
static uint32_t or_count = 0;
static uint32_t or_errors = 0;

static void or_run(void *) {
  or_count = 0;
  or_errors = 0;
  while (or_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    or_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  or_task = nullptr;
  vTaskDelete(nullptr);
}

static bool or_start(const String &q) {
  if (or_running)
    return false;
  or_running = true;
  xTaskCreate(or_run, "owe_replay", 4096, nullptr, 5, &or_task);
  return true;
}

static void or_stop() {
  or_running = false;
}

static void or_routes() {
  extern WebServer server;
  server.on("/api/owe replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("owe replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/owe replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("owe replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/owe replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(or_running ? 1 : 0) + ",\"count\":" + String(or_count) +
                    ",\"errors\":" + String(or_errors) + "}");
  });
}
