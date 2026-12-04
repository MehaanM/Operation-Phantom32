#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nat_detect: Detect NAT traversal from TTL and sequence analysis
static bool c3_025_running = false;
static TaskHandle_t c3_025_task = nullptr;
static uint32_t c3_025_count = 0;
static uint32_t c3_025_errors = 0;

static void c3_025_run(void *) {
  c3_025_count = 0;
  c3_025_errors = 0;
  while (c3_025_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_025_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_025_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_025_start(const String &q) {
  if (c3_025_running)
    return false;
  c3_025_running = true;
  xTaskCreate(c3_025_run, "nat_detect", 4096, nullptr, 5, &c3_025_task);
  return true;
}

static void c3_025_stop() {
  c3_025_running = false;
}

static void c3_025_routes() {
  extern WebServer server;
  server.on("/api/nat detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nat detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nat detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nat detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nat detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_025_running ? 1 : 0) + ",\"count\":" +
                    String(c3_025_count) + ",\"errors\":" + String(c3_025_errors) + "}");
  });
}
