#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// aggregate_overflow: Inject A-MPDU/A-MSDU with length values causing overflows
static bool ao_running = false;
static TaskHandle_t ao_task = nullptr;
static uint32_t ao_count = 0;
static uint32_t ao_errors = 0;

static void ao_run(void *) {
  ao_count = 0;
  ao_errors = 0;
  while (ao_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ao_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ao_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ao_start(const String &q) {
  if (ao_running)
    return false;
  ao_running = true;
  xTaskCreate(ao_run, "aggregate_overflow", 4096, nullptr, 5, &ao_task);
  return true;
}

static void ao_stop() {
  ao_running = false;
}

static void ao_routes() {
  extern WebServer server;
  server.on("/api/aggregate overflow/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("aggregate overflow", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/aggregate overflow/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("aggregate overflow");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/aggregate overflow/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ao_running ? 1 : 0) + ",\"count\":" + String(ao_count) +
                    ",\"errors\":" + String(ao_errors) + "}");
  });
}
