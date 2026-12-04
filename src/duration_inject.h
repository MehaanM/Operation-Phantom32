#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// duration_inject: Inject frames with specific NAV Duration values
static bool di7_running = false;
static TaskHandle_t di7_task = nullptr;
static uint32_t di7_count = 0;
static uint32_t di7_errors = 0;

static void di7_run(void *) {
  di7_count = 0;
  di7_errors = 0;
  while (di7_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di7_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di7_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di7_start(const String &q) {
  if (di7_running)
    return false;
  di7_running = true;
  xTaskCreate(di7_run, "duration_inject", 4096, nullptr, 5, &di7_task);
  return true;
}

static void di7_stop() {
  di7_running = false;
}

static void di7_routes() {
  extern WebServer server;
  server.on("/api/duration inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("duration inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/duration inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("duration inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/duration inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di7_running ? 1 : 0) + ",\"count\":" + String(di7_count) +
                    ",\"errors\":" + String(di7_errors) + "}");
  });
}
