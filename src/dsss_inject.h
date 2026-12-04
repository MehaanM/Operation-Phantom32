#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dsss_inject: Inject DSSS-CCK frames to test 11b/11g interoperability
static bool di9_running = false;
static TaskHandle_t di9_task = nullptr;
static uint32_t di9_count = 0;
static uint32_t di9_errors = 0;

static void di9_run(void *) {
  di9_count = 0;
  di9_errors = 0;
  while (di9_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di9_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di9_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di9_start(const String &q) {
  if (di9_running)
    return false;
  di9_running = true;
  xTaskCreate(di9_run, "dsss_inject", 4096, nullptr, 5, &di9_task);
  return true;
}

static void di9_stop() {
  di9_running = false;
}

static void di9_routes() {
  extern WebServer server;
  server.on("/api/dsss inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dsss inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dsss inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dsss inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dsss inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di9_running ? 1 : 0) + ",\"count\":" + String(di9_count) +
                    ",\"errors\":" + String(di9_errors) + "}");
  });
}
