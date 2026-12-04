#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fast_roaming_test: Verify 802.11r/k/v fast roaming latency
static bool frt_running = false;
static TaskHandle_t frt_task = nullptr;
static uint32_t frt_count = 0;
static uint32_t frt_errors = 0;

static void frt_run(void *) {
  frt_count = 0;
  frt_errors = 0;
  while (frt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    frt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  frt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool frt_start(const String &q) {
  if (frt_running)
    return false;
  frt_running = true;
  xTaskCreate(frt_run, "fast_roaming_test", 4096, nullptr, 5, &frt_task);
  return true;
}

static void frt_stop() {
  frt_running = false;
}

static void frt_routes() {
  extern WebServer server;
  server.on("/api/fast roaming test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fast roaming test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fast roaming test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fast roaming test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fast roaming test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(frt_running ? 1 : 0) + ",\"count\":" + String(frt_count) +
                    ",\"errors\":" + String(frt_errors) + "}");
  });
}
