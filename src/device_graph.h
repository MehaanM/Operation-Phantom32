#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// device_graph: Device relationship graph with vendor and type clustering
static bool dg_running = false;
static TaskHandle_t dg_task = nullptr;
static uint32_t dg_count = 0;
static uint32_t dg_errors = 0;

static void dg_run(void *) {
  dg_count = 0;
  dg_errors = 0;
  while (dg_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dg_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dg_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dg_start(const String &q) {
  if (dg_running)
    return false;
  dg_running = true;
  xTaskCreate(dg_run, "device_graph", 4096, nullptr, 5, &dg_task);
  return true;
}

static void dg_stop() {
  dg_running = false;
}

static void dg_routes() {
  extern WebServer server;
  server.on("/api/device graph/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("device graph", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/device graph/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("device graph");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/device graph/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dg_running ? 1 : 0) + ",\"count\":" + String(dg_count) +
                    ",\"errors\":" + String(dg_errors) + "}");
  });
}
