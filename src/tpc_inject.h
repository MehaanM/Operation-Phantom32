#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tpc_inject: Inject TPC Report and Request action frames
static bool ti_running = false;
static TaskHandle_t ti_task = nullptr;
static uint32_t ti_count = 0;
static uint32_t ti_errors = 0;

static void ti_run(void *) {
  ti_count = 0;
  ti_errors = 0;
  while (ti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti_start(const String &q) {
  if (ti_running)
    return false;
  ti_running = true;
  xTaskCreate(ti_run, "tpc_inject", 4096, nullptr, 5, &ti_task);
  return true;
}

static void ti_stop() {
  ti_running = false;
}

static void ti_routes() {
  extern WebServer server;
  server.on("/api/tpc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tpc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tpc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tpc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tpc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti_running ? 1 : 0) + ",\"count\":" + String(ti_count) +
                    ",\"errors\":" + String(ti_errors) + "}");
  });
}
