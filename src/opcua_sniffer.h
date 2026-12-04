#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// opcua_sniffer: Passive OPC-UA traffic sniffer
static bool os1_running = false;
static TaskHandle_t os1_task = nullptr;
static uint32_t os1_count = 0;
static uint32_t os1_errors = 0;

static void os1_run(void *) {
  os1_count = 0;
  os1_errors = 0;
  while (os1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    os1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  os1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool os1_start(const String &q) {
  if (os1_running)
    return false;
  os1_running = true;
  xTaskCreate(os1_run, "opcua_sniffer", 4096, nullptr, 5, &os1_task);
  return true;
}

static void os1_stop() {
  os1_running = false;
}

static void os1_routes() {
  extern WebServer server;
  server.on("/api/opcua sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("opcua sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/opcua sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("opcua sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/opcua sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(os1_running ? 1 : 0) + ",\"count\":" + String(os1_count) +
                    ",\"errors\":" + String(os1_errors) + "}");
  });
}
