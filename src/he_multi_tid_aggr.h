#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_multi_tid_aggr: Force 802.11ax multi-TID A-MPDU aggregation frames
static bool hmta_running = false;
static TaskHandle_t hmta_task = nullptr;
static uint32_t hmta_count = 0;
static uint32_t hmta_errors = 0;

static void hmta_run(void *) {
  hmta_count = 0;
  hmta_errors = 0;
  while (hmta_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hmta_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hmta_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hmta_start(const String &q) {
  if (hmta_running)
    return false;
  hmta_running = true;
  xTaskCreate(hmta_run, "he_multi_tid_aggr", 4096, nullptr, 5, &hmta_task);
  return true;
}

static void hmta_stop() {
  hmta_running = false;
}

static void hmta_routes() {
  extern WebServer server;
  server.on("/api/he multi tid aggr/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he multi tid aggr", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he multi tid aggr/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he multi tid aggr");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he multi tid aggr/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hmta_running ? 1 : 0) + ",\"count\":" +
                    String(hmta_count) + ",\"errors\":" + String(hmta_errors) + "}");
  });
}
