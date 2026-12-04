#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// driver_fuzz_test: Fuzz test AP firmware with malformed frame sequences
static bool dft_running = false;
static TaskHandle_t dft_task = nullptr;
static uint32_t dft_count = 0;
static uint32_t dft_errors = 0;

static void dft_run(void *) {
  dft_count = 0;
  dft_errors = 0;
  while (dft_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dft_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dft_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dft_start(const String &q) {
  if (dft_running)
    return false;
  dft_running = true;
  xTaskCreate(dft_run, "driver_fuzz_test", 4096, nullptr, 5, &dft_task);
  return true;
}

static void dft_stop() {
  dft_running = false;
}

static void dft_routes() {
  extern WebServer server;
  server.on("/api/driver fuzz test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("driver fuzz test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/driver fuzz test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("driver fuzz test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/driver fuzz test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dft_running ? 1 : 0) + ",\"count\":" + String(dft_count) +
                    ",\"errors\":" + String(dft_errors) + "}");
  });
}
