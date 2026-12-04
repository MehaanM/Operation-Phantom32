#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// batch_scan: Run multiple scan types in parallel
static bool bs1_running = false;
static TaskHandle_t bs1_task = nullptr;
static uint32_t bs1_count = 0;
static uint32_t bs1_errors = 0;

static void bs1_run(void *) {
  bs1_count = 0;
  bs1_errors = 0;
  while (bs1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bs1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bs1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bs1_start(const String &q) {
  if (bs1_running)
    return false;
  bs1_running = true;
  xTaskCreate(bs1_run, "batch_scan", 4096, nullptr, 5, &bs1_task);
  return true;
}

static void bs1_stop() {
  bs1_running = false;
}

static void bs1_routes() {
  extern WebServer server;
  server.on("/api/batch scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("batch scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/batch scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("batch scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/batch scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bs1_running ? 1 : 0) + ",\"count\":" + String(bs1_count) +
                    ",\"errors\":" + String(bs1_errors) + "}");
  });
}
