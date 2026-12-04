#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_inject: Append arbitrary Information Elements to beacon frames
static bool ii_running = false;
static TaskHandle_t ii_task = nullptr;
static uint32_t ii_count = 0;
static uint32_t ii_errors = 0;

static void ii_run(void *) {
  ii_count = 0;
  ii_errors = 0;
  while (ii_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ii_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ii_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ii_start(const String &q) {
  if (ii_running)
    return false;
  ii_running = true;
  xTaskCreate(ii_run, "ie_inject", 4096, nullptr, 5, &ii_task);
  return true;
}

static void ii_stop() {
  ii_running = false;
}

static void ii_routes() {
  extern WebServer server;
  server.on("/api/ie inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ii_running ? 1 : 0) + ",\"count\":" + String(ii_count) +
                    ",\"errors\":" + String(ii_errors) + "}");
  });
}
