#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// learning_mode: Learn normal network behaviour before switching to monitor mode
static bool lm_running = false;
static TaskHandle_t lm_task = nullptr;
static uint32_t lm_count = 0;
static uint32_t lm_errors = 0;

static void lm_run(void *) {
  lm_count = 0;
  lm_errors = 0;
  while (lm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lm_start(const String &q) {
  if (lm_running)
    return false;
  lm_running = true;
  xTaskCreate(lm_run, "learning_mode", 4096, nullptr, 5, &lm_task);
  return true;
}

static void lm_stop() {
  lm_running = false;
}

static void lm_routes() {
  extern WebServer server;
  server.on("/api/learning mode/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("learning mode", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/learning mode/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("learning mode");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/learning mode/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lm_running ? 1 : 0) + ",\"count\":" + String(lm_count) +
                    ",\"errors\":" + String(lm_errors) + "}");
  });
}
