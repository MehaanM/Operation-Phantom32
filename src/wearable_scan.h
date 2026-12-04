#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wearable_scan: Scan and identify wearable devices (smartwatches, fitness)
static bool ws3_running = false;
static TaskHandle_t ws3_task = nullptr;
static uint32_t ws3_count = 0;
static uint32_t ws3_errors = 0;

static void ws3_run(void *) {
  ws3_count = 0;
  ws3_errors = 0;
  while (ws3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ws3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ws3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ws3_start(const String &q) {
  if (ws3_running)
    return false;
  ws3_running = true;
  xTaskCreate(ws3_run, "wearable_scan", 4096, nullptr, 5, &ws3_task);
  return true;
}

static void ws3_stop() {
  ws3_running = false;
}

static void ws3_routes() {
  extern WebServer server;
  server.on("/api/wearable scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wearable scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wearable scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wearable scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wearable scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ws3_running ? 1 : 0) + ",\"count\":" + String(ws3_count) +
                    ",\"errors\":" + String(ws3_errors) + "}");
  });
}
