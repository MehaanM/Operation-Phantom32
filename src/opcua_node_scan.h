#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// opcua_node_scan: Browse OPC-UA address space for exposed nodes and variables
static bool ons_running = false;
static TaskHandle_t ons_task = nullptr;
static uint32_t ons_count = 0;
static uint32_t ons_errors = 0;

static void ons_run(void *) {
  ons_count = 0;
  ons_errors = 0;
  while (ons_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ons_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ons_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ons_start(const String &q) {
  if (ons_running)
    return false;
  ons_running = true;
  xTaskCreate(ons_run, "opcua_node_scan", 4096, nullptr, 5, &ons_task);
  return true;
}

static void ons_stop() {
  ons_running = false;
}

static void ons_routes() {
  extern WebServer server;
  server.on("/api/opcua node scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("opcua node scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/opcua node scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("opcua node scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/opcua node scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ons_running ? 1 : 0) + ",\"count\":" + String(ons_count) +
                    ",\"errors\":" + String(ons_errors) + "}");
  });
}
