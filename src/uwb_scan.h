#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uwb_scan: Scan for UWB-capable devices (AirTag, iPhone) in range
static bool us1_running = false;
static TaskHandle_t us1_task = nullptr;
static uint32_t us1_count = 0;
static uint32_t us1_errors = 0;

static void us1_run(void *) {
  us1_count = 0;
  us1_errors = 0;
  while (us1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    us1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  us1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool us1_start(const String &q) {
  if (us1_running)
    return false;
  us1_running = true;
  xTaskCreate(us1_run, "uwb_scan", 4096, nullptr, 5, &us1_task);
  return true;
}

static void us1_stop() {
  us1_running = false;
}

static void us1_routes() {
  extern WebServer server;
  server.on("/api/uwb scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uwb scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uwb scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uwb scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uwb scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(us1_running ? 1 : 0) + ",\"count\":" + String(us1_count) +
                    ",\"errors\":" + String(us1_errors) + "}");
  });
}
