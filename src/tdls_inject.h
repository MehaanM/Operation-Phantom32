#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tdls_inject: Inject TDLS Setup Request frames to establish direct links
static bool ti4_running = false;
static TaskHandle_t ti4_task = nullptr;
static uint32_t ti4_count = 0;
static uint32_t ti4_errors = 0;

static void ti4_run(void *) {
  ti4_count = 0;
  ti4_errors = 0;
  while (ti4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti4_start(const String &q) {
  if (ti4_running)
    return false;
  ti4_running = true;
  xTaskCreate(ti4_run, "tdls_inject", 4096, nullptr, 5, &ti4_task);
  return true;
}

static void ti4_stop() {
  ti4_running = false;
}

static void ti4_routes() {
  extern WebServer server;
  server.on("/api/tdls inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tdls inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tdls inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tdls inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tdls inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti4_running ? 1 : 0) + ",\"count\":" + String(ti4_count) +
                    ",\"errors\":" + String(ti4_errors) + "}");
  });
}
