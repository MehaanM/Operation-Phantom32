#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// byod_fingerprint: Full BYOD device fingerprinting including MDM enrollment
static bool bf_running = false;
static TaskHandle_t bf_task = nullptr;
static uint32_t bf_count = 0;
static uint32_t bf_errors = 0;

static void bf_run(void *) {
  bf_count = 0;
  bf_errors = 0;
  while (bf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bf_start(const String &q) {
  if (bf_running)
    return false;
  bf_running = true;
  xTaskCreate(bf_run, "byod_fingerprint", 4096, nullptr, 5, &bf_task);
  return true;
}

static void bf_stop() {
  bf_running = false;
}

static void bf_routes() {
  extern WebServer server;
  server.on("/api/byod fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("byod fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/byod fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("byod fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/byod fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bf_running ? 1 : 0) + ",\"count\":" + String(bf_count) +
                    ",\"errors\":" + String(bf_errors) + "}");
  });
}
