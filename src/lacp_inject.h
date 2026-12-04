#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// lacp_inject: Inject LACP frames to manipulate link aggregation
static bool c3_020_running = false;
static TaskHandle_t c3_020_task = nullptr;
static uint32_t c3_020_count = 0;
static uint32_t c3_020_errors = 0;

static void c3_020_run(void *) {
  c3_020_count = 0;
  c3_020_errors = 0;
  while (c3_020_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_020_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_020_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_020_start(const String &q) {
  if (c3_020_running)
    return false;
  c3_020_running = true;
  xTaskCreate(c3_020_run, "lacp_inject", 4096, nullptr, 5, &c3_020_task);
  return true;
}

static void c3_020_stop() {
  c3_020_running = false;
}

static void c3_020_routes() {
  extern WebServer server;
  server.on("/api/lacp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("lacp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/lacp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("lacp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/lacp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_020_running ? 1 : 0) + ",\"count\":" +
                    String(c3_020_count) + ",\"errors\":" + String(c3_020_errors) + "}");
  });
}
