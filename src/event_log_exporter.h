#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// event_log_exporter: Export the firmware event log to SD card or serial
static bool ele_running = false;
static TaskHandle_t ele_task = nullptr;
static uint32_t ele_count = 0;
static uint32_t ele_errors = 0;

static void ele_run(void *) {
  ele_count = 0;
  ele_errors = 0;
  while (ele_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ele_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ele_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ele_start(const String &q) {
  if (ele_running)
    return false;
  ele_running = true;
  xTaskCreate(ele_run, "event_log_exporter", 4096, nullptr, 5, &ele_task);
  return true;
}

static void ele_stop() {
  ele_running = false;
}

static void ele_routes() {
  extern WebServer server;
  server.on("/api/event log exporter/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("event log exporter", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/event log exporter/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("event log exporter");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/event log exporter/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ele_running ? 1 : 0) + ",\"count\":" + String(ele_count) +
                    ",\"errors\":" + String(ele_errors) + "}");
  });
}
