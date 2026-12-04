#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dnp3_inject: Inject DNP3 application layer frames
static bool di3_running = false;
static TaskHandle_t di3_task = nullptr;
static uint32_t di3_count = 0;
static uint32_t di3_errors = 0;

static void di3_run(void *) {
  di3_count = 0;
  di3_errors = 0;
  while (di3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di3_start(const String &q) {
  if (di3_running)
    return false;
  di3_running = true;
  xTaskCreate(di3_run, "dnp3_inject", 4096, nullptr, 5, &di3_task);
  return true;
}

static void di3_stop() {
  di3_running = false;
}

static void di3_routes() {
  extern WebServer server;
  server.on("/api/dnp3 inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dnp3 inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dnp3 inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dnp3 inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dnp3 inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di3_running ? 1 : 0) + ",\"count\":" + String(di3_count) +
                    ",\"errors\":" + String(di3_errors) + "}");
  });
}
