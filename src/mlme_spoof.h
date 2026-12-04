#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mlme_spoof: Forge MLME frames with arbitrary addresses and body
static bool ms_running = false;
static TaskHandle_t ms_task = nullptr;
static uint32_t ms_count = 0;
static uint32_t ms_errors = 0;

static void ms_run(void *) {
  ms_count = 0;
  ms_errors = 0;
  while (ms_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms_start(const String &q) {
  if (ms_running)
    return false;
  ms_running = true;
  xTaskCreate(ms_run, "mlme_spoof", 4096, nullptr, 5, &ms_task);
  return true;
}

static void ms_stop() {
  ms_running = false;
}

static void ms_routes() {
  extern WebServer server;
  server.on("/api/mlme spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mlme spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mlme spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mlme spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mlme spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms_running ? 1 : 0) + ",\"count\":" + String(ms_count) +
                    ",\"errors\":" + String(ms_errors) + "}");
  });
}
