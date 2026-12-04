#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// neighbor_aware_scan: Scan for 802.11 Neighbor Aware Networking sessions
static bool nas_running = false;
static TaskHandle_t nas_task = nullptr;
static uint32_t nas_count = 0;
static uint32_t nas_errors = 0;

static void nas_run(void *) {
  nas_count = 0;
  nas_errors = 0;
  while (nas_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nas_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nas_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nas_start(const String &q) {
  if (nas_running)
    return false;
  nas_running = true;
  xTaskCreate(nas_run, "neighbor_aware_scan", 4096, nullptr, 5, &nas_task);
  return true;
}

static void nas_stop() {
  nas_running = false;
}

static void nas_routes() {
  extern WebServer server;
  server.on("/api/neighbor aware scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("neighbor aware scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/neighbor aware scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("neighbor aware scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/neighbor aware scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nas_running ? 1 : 0) + ",\"count\":" + String(nas_count) +
                    ",\"errors\":" + String(nas_errors) + "}");
  });
}
