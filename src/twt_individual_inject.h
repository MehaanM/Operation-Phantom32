#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_individual_inject: Inject TWT individual agreement frames
static bool tii_running = false;
static TaskHandle_t tii_task = nullptr;
static uint32_t tii_count = 0;
static uint32_t tii_errors = 0;

static void tii_run(void *) {
  tii_count = 0;
  tii_errors = 0;
  while (tii_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tii_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tii_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tii_start(const String &q) {
  if (tii_running)
    return false;
  tii_running = true;
  xTaskCreate(tii_run, "twt_individual_inject", 4096, nullptr, 5, &tii_task);
  return true;
}

static void tii_stop() {
  tii_running = false;
}

static void tii_routes() {
  extern WebServer server;
  server.on("/api/twt individual inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt individual inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt individual inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt individual inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt individual inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tii_running ? 1 : 0) + ",\"count\":" + String(tii_count) +
                    ",\"errors\":" + String(tii_errors) + "}");
  });
}
