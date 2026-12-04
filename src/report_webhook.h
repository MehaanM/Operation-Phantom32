#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// report_webhook: Send report summaries to a configured webhook URL
static bool rw_running = false;
static TaskHandle_t rw_task = nullptr;
static uint32_t rw_count = 0;
static uint32_t rw_errors = 0;

static void rw_run(void *) {
  rw_count = 0;
  rw_errors = 0;
  while (rw_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rw_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rw_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rw_start(const String &q) {
  if (rw_running)
    return false;
  rw_running = true;
  xTaskCreate(rw_run, "report_webhook", 4096, nullptr, 5, &rw_task);
  return true;
}

static void rw_stop() {
  rw_running = false;
}

static void rw_routes() {
  extern WebServer server;
  server.on("/api/report webhook/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("report webhook", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/report webhook/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("report webhook");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/report webhook/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rw_running ? 1 : 0) + ",\"count\":" + String(rw_count) +
                    ",\"errors\":" + String(rw_errors) + "}");
  });
}
