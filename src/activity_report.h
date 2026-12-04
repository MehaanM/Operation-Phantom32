#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// activity_report: Generate activity reports per observed device
static bool ar6_running = false;
static TaskHandle_t ar6_task = nullptr;
static uint32_t ar6_count = 0;
static uint32_t ar6_errors = 0;

static void ar6_run(void *) {
  ar6_count = 0;
  ar6_errors = 0;
  while (ar6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar6_start(const String &q) {
  if (ar6_running)
    return false;
  ar6_running = true;
  xTaskCreate(ar6_run, "activity_report", 4096, nullptr, 5, &ar6_task);
  return true;
}

static void ar6_stop() {
  ar6_running = false;
}

static void ar6_routes() {
  extern WebServer server;
  server.on("/api/activity report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("activity report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/activity report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("activity report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/activity report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar6_running ? 1 : 0) + ",\"count\":" + String(ar6_count) +
                    ",\"errors\":" + String(ar6_errors) + "}");
  });
}
