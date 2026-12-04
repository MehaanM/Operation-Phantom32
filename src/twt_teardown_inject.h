#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_teardown_inject: Inject TWT teardown frames to disrupt scheduled wake times
static bool tti_running = false;
static TaskHandle_t tti_task = nullptr;
static uint32_t tti_count = 0;
static uint32_t tti_errors = 0;

static void tti_run(void *) {
  tti_count = 0;
  tti_errors = 0;
  while (tti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tti_start(const String &q) {
  if (tti_running)
    return false;
  tti_running = true;
  xTaskCreate(tti_run, "twt_teardown_inject", 4096, nullptr, 5, &tti_task);
  return true;
}

static void tti_stop() {
  tti_running = false;
}

static void tti_routes() {
  extern WebServer server;
  server.on("/api/twt teardown inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt teardown inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt teardown inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt teardown inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt teardown inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tti_running ? 1 : 0) + ",\"count\":" + String(tti_count) +
                    ",\"errors\":" + String(tti_errors) + "}");
  });
}
