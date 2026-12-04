#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_history: AP appearance and configuration change history
static bool ah_running = false;
static TaskHandle_t ah_task = nullptr;
static uint32_t ah_count = 0;
static uint32_t ah_errors = 0;

static void ah_run(void *) {
  ah_count = 0;
  ah_errors = 0;
  while (ah_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ah_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ah_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ah_start(const String &q) {
  if (ah_running)
    return false;
  ah_running = true;
  xTaskCreate(ah_run, "ap_history", 4096, nullptr, 5, &ah_task);
  return true;
}

static void ah_stop() {
  ah_running = false;
}

static void ah_routes() {
  extern WebServer server;
  server.on("/api/ap history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ah_running ? 1 : 0) + ",\"count\":" + String(ah_count) +
                    ",\"errors\":" + String(ah_errors) + "}");
  });
}
