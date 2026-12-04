#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mimo_rank_estimate: Estimate MIMO channel matrix rank from NDP frames
static bool mre_running = false;
static TaskHandle_t mre_task = nullptr;
static uint32_t mre_count = 0;
static uint32_t mre_errors = 0;

static void mre_run(void *) {
  mre_count = 0;
  mre_errors = 0;
  while (mre_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mre_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mre_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mre_start(const String &q) {
  if (mre_running)
    return false;
  mre_running = true;
  xTaskCreate(mre_run, "mimo_rank_estimate", 4096, nullptr, 5, &mre_task);
  return true;
}

static void mre_stop() {
  mre_running = false;
}

static void mre_routes() {
  extern WebServer server;
  server.on("/api/mimo rank estimate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mimo rank estimate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mimo rank estimate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mimo rank estimate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mimo rank estimate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mre_running ? 1 : 0) + ",\"count\":" + String(mre_count) +
                    ",\"errors\":" + String(mre_errors) + "}");
  });
}
