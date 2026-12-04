#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rf_fingerprint: RF emitter fingerprinting from modulation characteristics
static bool rf1_running = false;
static TaskHandle_t rf1_task = nullptr;
static uint32_t rf1_count = 0;
static uint32_t rf1_errors = 0;

static void rf1_run(void *) {
  rf1_count = 0;
  rf1_errors = 0;
  while (rf1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rf1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rf1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rf1_start(const String &q) {
  if (rf1_running)
    return false;
  rf1_running = true;
  xTaskCreate(rf1_run, "rf_fingerprint", 4096, nullptr, 5, &rf1_task);
  return true;
}

static void rf1_stop() {
  rf1_running = false;
}

static void rf1_routes() {
  extern WebServer server;
  server.on("/api/rf fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rf fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rf fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rf fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rf fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rf1_running ? 1 : 0) + ",\"count\":" + String(rf1_count) +
                    ",\"errors\":" + String(rf1_errors) + "}");
  });
}
