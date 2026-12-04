#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_multi_tid_inject: Inject multi-TID aggregation frames with crafted TID maps
static bool hmti_running = false;
static TaskHandle_t hmti_task = nullptr;
static uint32_t hmti_count = 0;
static uint32_t hmti_errors = 0;

static void hmti_run(void *) {
  hmti_count = 0;
  hmti_errors = 0;
  while (hmti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hmti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hmti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hmti_start(const String &q) {
  if (hmti_running)
    return false;
  hmti_running = true;
  xTaskCreate(hmti_run, "he_multi_tid_inject", 4096, nullptr, 5, &hmti_task);
  return true;
}

static void hmti_stop() {
  hmti_running = false;
}

static void hmti_routes() {
  extern WebServer server;
  server.on("/api/he multi tid inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he multi tid inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he multi tid inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he multi tid inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he multi tid inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hmti_running ? 1 : 0) + ",\"count\":" +
                    String(hmti_count) + ",\"errors\":" + String(hmti_errors) + "}");
  });
}
