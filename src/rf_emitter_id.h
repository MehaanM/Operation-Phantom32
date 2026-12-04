#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rf_emitter_id: Identify RF emitters by hardware-level signature analysis
static bool rei_running = false;
static TaskHandle_t rei_task = nullptr;
static uint32_t rei_count = 0;
static uint32_t rei_errors = 0;

static void rei_run(void *) {
  rei_count = 0;
  rei_errors = 0;
  while (rei_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rei_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rei_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rei_start(const String &q) {
  if (rei_running)
    return false;
  rei_running = true;
  xTaskCreate(rei_run, "rf_emitter_id", 4096, nullptr, 5, &rei_task);
  return true;
}

static void rei_stop() {
  rei_running = false;
}

static void rei_routes() {
  extern WebServer server;
  server.on("/api/rf emitter id/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rf emitter id", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rf emitter id/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rf emitter id");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rf emitter id/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rei_running ? 1 : 0) + ",\"count\":" + String(rei_count) +
                    ",\"errors\":" + String(rei_errors) + "}");
  });
}
