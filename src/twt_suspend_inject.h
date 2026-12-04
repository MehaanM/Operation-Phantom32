#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_suspend_inject: Inject TWT suspend/resume frames
static bool tsi_running = false;
static TaskHandle_t tsi_task = nullptr;
static uint32_t tsi_count = 0;
static uint32_t tsi_errors = 0;

static void tsi_run(void *) {
  tsi_count = 0;
  tsi_errors = 0;
  while (tsi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tsi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tsi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tsi_start(const String &q) {
  if (tsi_running)
    return false;
  tsi_running = true;
  xTaskCreate(tsi_run, "twt_suspend_inject", 4096, nullptr, 5, &tsi_task);
  return true;
}

static void tsi_stop() {
  tsi_running = false;
}

static void tsi_routes() {
  extern WebServer server;
  server.on("/api/twt suspend inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt suspend inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt suspend inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt suspend inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt suspend inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tsi_running ? 1 : 0) + ",\"count\":" + String(tsi_count) +
                    ",\"errors\":" + String(tsi_errors) + "}");
  });
}
