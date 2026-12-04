#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frequency_shift_inject: Inject frames at off-center frequencies via HW tuning
static bool fsi_running = false;
static TaskHandle_t fsi_task = nullptr;
static uint32_t fsi_count = 0;
static uint32_t fsi_errors = 0;

static void fsi_run(void *) {
  fsi_count = 0;
  fsi_errors = 0;
  while (fsi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fsi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fsi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fsi_start(const String &q) {
  if (fsi_running)
    return false;
  fsi_running = true;
  xTaskCreate(fsi_run, "frequency_shift_inject", 4096, nullptr, 5, &fsi_task);
  return true;
}

static void fsi_stop() {
  fsi_running = false;
}

static void fsi_routes() {
  extern WebServer server;
  server.on("/api/frequency shift inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frequency shift inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frequency shift inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frequency shift inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frequency shift inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fsi_running ? 1 : 0) + ",\"count\":" + String(fsi_count) +
                    ",\"errors\":" + String(fsi_errors) + "}");
  });
}
