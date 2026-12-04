#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tsf_sync_attack: Attack TSF synchronization to desynchronize a BSS
static bool tsa_running = false;
static TaskHandle_t tsa_task = nullptr;
static uint32_t tsa_count = 0;
static uint32_t tsa_errors = 0;

static void tsa_run(void *) {
  tsa_count = 0;
  tsa_errors = 0;
  while (tsa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tsa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tsa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tsa_start(const String &q) {
  if (tsa_running)
    return false;
  tsa_running = true;
  xTaskCreate(tsa_run, "tsf_sync_attack", 4096, nullptr, 5, &tsa_task);
  return true;
}

static void tsa_stop() {
  tsa_running = false;
}

static void tsa_routes() {
  extern WebServer server;
  server.on("/api/tsf sync attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tsf sync attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tsf sync attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tsf sync attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tsf sync attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tsa_running ? 1 : 0) + ",\"count\":" + String(tsa_count) +
                    ",\"errors\":" + String(tsa_errors) + "}");
  });
}
