#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// kpi_monitor: Monitor key performance indicators for the wireless network
static bool km_running = false;
static TaskHandle_t km_task = nullptr;
static uint32_t km_count = 0;
static uint32_t km_errors = 0;

static void km_run(void *) {
  km_count = 0;
  km_errors = 0;
  while (km_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    km_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  km_task = nullptr;
  vTaskDelete(nullptr);
}

static bool km_start(const String &q) {
  if (km_running)
    return false;
  km_running = true;
  xTaskCreate(km_run, "kpi_monitor", 4096, nullptr, 5, &km_task);
  return true;
}

static void km_stop() {
  km_running = false;
}

static void km_routes() {
  extern WebServer server;
  server.on("/api/kpi monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("kpi monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/kpi monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("kpi monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/kpi monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(km_running ? 1 : 0) + ",\"count\":" + String(km_count) +
                    ",\"errors\":" + String(km_errors) + "}");
  });
}
