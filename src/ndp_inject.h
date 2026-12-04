#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ndp_inject: Inject Null Data Packets with manipulated power-save flags
static bool ni_running = false;
static TaskHandle_t ni_task = nullptr;
static uint32_t ni_count = 0;
static uint32_t ni_errors = 0;

static void ni_run(void *) {
  ni_count = 0;
  ni_errors = 0;
  while (ni_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ni_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ni_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ni_start(const String &q) {
  if (ni_running)
    return false;
  ni_running = true;
  xTaskCreate(ni_run, "ndp_inject", 4096, nullptr, 5, &ni_task);
  return true;
}

static void ni_stop() {
  ni_running = false;
}

static void ni_routes() {
  extern WebServer server;
  server.on("/api/ndp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ndp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ndp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ndp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ndp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ni_running ? 1 : 0) + ",\"count\":" + String(ni_count) +
                    ",\"errors\":" + String(ni_errors) + "}");
  });
}
