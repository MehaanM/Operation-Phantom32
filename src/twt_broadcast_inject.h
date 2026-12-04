#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_broadcast_inject: Inject TWT broadcast setup frames
static bool tbi_running = false;
static TaskHandle_t tbi_task = nullptr;
static uint32_t tbi_count = 0;
static uint32_t tbi_errors = 0;

static void tbi_run(void *) {
  tbi_count = 0;
  tbi_errors = 0;
  while (tbi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tbi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tbi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tbi_start(const String &q) {
  if (tbi_running)
    return false;
  tbi_running = true;
  xTaskCreate(tbi_run, "twt_broadcast_inject", 4096, nullptr, 5, &tbi_task);
  return true;
}

static void tbi_stop() {
  tbi_running = false;
}

static void tbi_routes() {
  extern WebServer server;
  server.on("/api/twt broadcast inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt broadcast inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt broadcast inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt broadcast inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt broadcast inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tbi_running ? 1 : 0) + ",\"count\":" + String(tbi_count) +
                    ",\"errors\":" + String(tbi_errors) + "}");
  });
}
