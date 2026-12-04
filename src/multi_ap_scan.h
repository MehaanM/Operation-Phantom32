#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// multi_ap_scan: Enumerate all APs in a Multi-AP deployment
static bool mas_running = false;
static TaskHandle_t mas_task = nullptr;
static uint32_t mas_count = 0;
static uint32_t mas_errors = 0;

static void mas_run(void *) {
  mas_count = 0;
  mas_errors = 0;
  while (mas_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mas_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mas_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mas_start(const String &q) {
  if (mas_running)
    return false;
  mas_running = true;
  xTaskCreate(mas_run, "multi_ap_scan", 4096, nullptr, 5, &mas_task);
  return true;
}

static void mas_stop() {
  mas_running = false;
}

static void mas_routes() {
  extern WebServer server;
  server.on("/api/multi ap scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("multi ap scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/multi ap scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("multi ap scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/multi ap scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mas_running ? 1 : 0) + ",\"count\":" + String(mas_count) +
                    ",\"errors\":" + String(mas_errors) + "}");
  });
}
