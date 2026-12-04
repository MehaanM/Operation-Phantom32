#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// network_graph: Build a graph of all network relationships from frames
static bool ng_running = false;
static TaskHandle_t ng_task = nullptr;
static uint32_t ng_count = 0;
static uint32_t ng_errors = 0;

static void ng_run(void *) {
  ng_count = 0;
  ng_errors = 0;
  while (ng_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ng_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ng_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ng_start(const String &q) {
  if (ng_running)
    return false;
  ng_running = true;
  xTaskCreate(ng_run, "network_graph", 4096, nullptr, 5, &ng_task);
  return true;
}

static void ng_stop() {
  ng_running = false;
}

static void ng_routes() {
  extern WebServer server;
  server.on("/api/network graph/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("network graph", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/network graph/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("network graph");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/network graph/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ng_running ? 1 : 0) + ",\"count\":" + String(ng_count) +
                    ",\"errors\":" + String(ng_errors) + "}");
  });
}
