#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nan_scan: Scan for Wi-Fi NAN (Neighbor Awareness Networking) sessions
static bool ns1_running = false;
static TaskHandle_t ns1_task = nullptr;
static uint32_t ns1_count = 0;
static uint32_t ns1_errors = 0;

static void ns1_run(void *) {
  ns1_count = 0;
  ns1_errors = 0;
  while (ns1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ns1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ns1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ns1_start(const String &q) {
  if (ns1_running)
    return false;
  ns1_running = true;
  xTaskCreate(ns1_run, "nan_scan", 4096, nullptr, 5, &ns1_task);
  return true;
}

static void ns1_stop() {
  ns1_running = false;
}

static void ns1_routes() {
  extern WebServer server;
  server.on("/api/nan scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nan scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nan scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nan scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nan scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ns1_running ? 1 : 0) + ",\"count\":" + String(ns1_count) +
                    ",\"errors\":" + String(ns1_errors) + "}");
  });
}
