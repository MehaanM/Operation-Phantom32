#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// erp_timing: Measure ERP protection mode response latency
static bool et1_running = false;
static TaskHandle_t et1_task = nullptr;
static uint32_t et1_count = 0;
static uint32_t et1_errors = 0;

static void et1_run(void *) {
  et1_count = 0;
  et1_errors = 0;
  while (et1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    et1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  et1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool et1_start(const String &q) {
  if (et1_running)
    return false;
  et1_running = true;
  xTaskCreate(et1_run, "erp_timing", 4096, nullptr, 5, &et1_task);
  return true;
}

static void et1_stop() {
  et1_running = false;
}

static void et1_routes() {
  extern WebServer server;
  server.on("/api/erp timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("erp timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/erp timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("erp timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/erp timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(et1_running ? 1 : 0) + ",\"count\":" + String(et1_count) +
                    ",\"errors\":" + String(et1_errors) + "}");
  });
}
