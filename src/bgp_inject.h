#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bgp_inject: Inject BGP keepalive/update frames to test routing
static bool c3_039_running = false;
static TaskHandle_t c3_039_task = nullptr;
static uint32_t c3_039_count = 0;
static uint32_t c3_039_errors = 0;

static void c3_039_run(void *) {
  c3_039_count = 0;
  c3_039_errors = 0;
  while (c3_039_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_039_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_039_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_039_start(const String &q) {
  if (c3_039_running)
    return false;
  c3_039_running = true;
  xTaskCreate(c3_039_run, "bgp_inject", 4096, nullptr, 5, &c3_039_task);
  return true;
}

static void c3_039_stop() {
  c3_039_running = false;
}

static void c3_039_routes() {
  extern WebServer server;
  server.on("/api/bgp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bgp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bgp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bgp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bgp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_039_running ? 1 : 0) + ",\"count\":" +
                    String(c3_039_count) + ",\"errors\":" + String(c3_039_errors) + "}");
  });
}
