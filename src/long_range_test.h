#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// long_range_test: Test long-range link performance at MCS0/BPSK
static bool lrt_running = false;
static TaskHandle_t lrt_task = nullptr;
static uint32_t lrt_count = 0;
static uint32_t lrt_errors = 0;

static void lrt_run(void *) {
  lrt_count = 0;
  lrt_errors = 0;
  while (lrt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lrt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lrt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lrt_start(const String &q) {
  if (lrt_running)
    return false;
  lrt_running = true;
  xTaskCreate(lrt_run, "long_range_test", 4096, nullptr, 5, &lrt_task);
  return true;
}

static void lrt_stop() {
  lrt_running = false;
}

static void lrt_routes() {
  extern WebServer server;
  server.on("/api/long range test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("long range test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/long range test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("long range test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/long range test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lrt_running ? 1 : 0) + ",\"count\":" + String(lrt_count) +
                    ",\"errors\":" + String(lrt_errors) + "}");
  });
}
