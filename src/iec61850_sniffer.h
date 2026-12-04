#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// iec61850_sniffer: IEC 61850 GOOSE/MMS traffic sniffer
static bool is_running = false;
static TaskHandle_t is_task = nullptr;
static uint32_t is_count = 0;
static uint32_t is_errors = 0;

static void is_run(void *) {
  is_count = 0;
  is_errors = 0;
  while (is_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    is_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  is_task = nullptr;
  vTaskDelete(nullptr);
}

static bool is_start(const String &q) {
  if (is_running)
    return false;
  is_running = true;
  xTaskCreate(is_run, "iec61850_sniffer", 4096, nullptr, 5, &is_task);
  return true;
}

static void is_stop() {
  is_running = false;
}

static void is_routes() {
  extern WebServer server;
  server.on("/api/iec61850 sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("iec61850 sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/iec61850 sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("iec61850 sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/iec61850 sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(is_running ? 1 : 0) + ",\"count\":" + String(is_count) +
                    ",\"errors\":" + String(is_errors) + "}");
  });
}
