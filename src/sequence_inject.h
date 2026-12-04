#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sequence_inject: Inject frames with specific sequence number values
static bool si_running = false;
static TaskHandle_t si_task = nullptr;
static uint32_t si_count = 0;
static uint32_t si_errors = 0;

static void si_run(void *) {
  si_count = 0;
  si_errors = 0;
  while (si_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    si_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  si_task = nullptr;
  vTaskDelete(nullptr);
}

static bool si_start(const String &q) {
  if (si_running)
    return false;
  si_running = true;
  xTaskCreate(si_run, "sequence_inject", 4096, nullptr, 5, &si_task);
  return true;
}

static void si_stop() {
  si_running = false;
}

static void si_routes() {
  extern WebServer server;
  server.on("/api/sequence inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sequence inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sequence inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sequence inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sequence inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(si_running ? 1 : 0) + ",\"count\":" + String(si_count) +
                    ",\"errors\":" + String(si_errors) + "}");
  });
}
