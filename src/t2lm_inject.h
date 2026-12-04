#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// t2lm_inject: Inject TID-to-Link Mapping frames to disrupt MLO sessions
static bool ti3_running = false;
static TaskHandle_t ti3_task = nullptr;
static uint32_t ti3_count = 0;
static uint32_t ti3_errors = 0;

static void ti3_run(void *) {
  ti3_count = 0;
  ti3_errors = 0;
  while (ti3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti3_start(const String &q) {
  if (ti3_running)
    return false;
  ti3_running = true;
  xTaskCreate(ti3_run, "t2lm_inject", 4096, nullptr, 5, &ti3_task);
  return true;
}

static void ti3_stop() {
  ti3_running = false;
}

static void ti3_routes() {
  extern WebServer server;
  server.on("/api/t2lm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("t2lm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/t2lm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("t2lm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/t2lm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti3_running ? 1 : 0) + ",\"count\":" + String(ti3_count) +
                    ",\"errors\":" + String(ti3_errors) + "}");
  });
}
