#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// modbus_sniffer: Passive Modbus TCP/RTU sniffer
static bool ms2_running = false;
static TaskHandle_t ms2_task = nullptr;
static uint32_t ms2_count = 0;
static uint32_t ms2_errors = 0;

static void ms2_run(void *) {
  ms2_count = 0;
  ms2_errors = 0;
  while (ms2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms2_start(const String &q) {
  if (ms2_running)
    return false;
  ms2_running = true;
  xTaskCreate(ms2_run, "modbus_sniffer", 4096, nullptr, 5, &ms2_task);
  return true;
}

static void ms2_stop() {
  ms2_running = false;
}

static void ms2_routes() {
  extern WebServer server;
  server.on("/api/modbus sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("modbus sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/modbus sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("modbus sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/modbus sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms2_running ? 1 : 0) + ",\"count\":" + String(ms2_count) +
                    ",\"errors\":" + String(ms2_errors) + "}");
  });
}
