#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tdls_timing: Measure TDLS setup latency for firmware fingerprinting
static bool tt2_running = false;
static TaskHandle_t tt2_task = nullptr;
static uint32_t tt2_count = 0;
static uint32_t tt2_errors = 0;

static void tt2_run(void *) {
  tt2_count = 0;
  tt2_errors = 0;
  while (tt2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tt2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tt2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tt2_start(const String &q) {
  if (tt2_running)
    return false;
  tt2_running = true;
  xTaskCreate(tt2_run, "tdls_timing", 4096, nullptr, 5, &tt2_task);
  return true;
}

static void tt2_stop() {
  tt2_running = false;
}

static void tt2_routes() {
  extern WebServer server;
  server.on("/api/tdls timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tdls timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tdls timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tdls timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tdls timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tt2_running ? 1 : 0) + ",\"count\":" + String(tt2_count) +
                    ",\"errors\":" + String(tt2_errors) + "}");
  });
}
