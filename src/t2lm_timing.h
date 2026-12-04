#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// t2lm_timing: Time T2LM response latency for AP firmware fingerprinting
static bool tt_running = false;
static TaskHandle_t tt_task = nullptr;
static uint32_t tt_count = 0;
static uint32_t tt_errors = 0;

static void tt_run(void *) {
  tt_count = 0;
  tt_errors = 0;
  while (tt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tt_start(const String &q) {
  if (tt_running)
    return false;
  tt_running = true;
  xTaskCreate(tt_run, "t2lm_timing", 4096, nullptr, 5, &tt_task);
  return true;
}

static void tt_stop() {
  tt_running = false;
}

static void tt_routes() {
  extern WebServer server;
  server.on("/api/t2lm timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("t2lm timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/t2lm timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("t2lm timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/t2lm timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tt_running ? 1 : 0) + ",\"count\":" + String(tt_count) +
                    ",\"errors\":" + String(tt_errors) + "}");
  });
}
