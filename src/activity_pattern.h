#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// activity_pattern: Identify recurring activity patterns per device
static bool ap1_running = false;
static TaskHandle_t ap1_task = nullptr;
static uint32_t ap1_count = 0;
static uint32_t ap1_errors = 0;

static void ap1_run(void *) {
  ap1_count = 0;
  ap1_errors = 0;
  while (ap1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ap1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ap1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ap1_start(const String &q) {
  if (ap1_running)
    return false;
  ap1_running = true;
  xTaskCreate(ap1_run, "activity_pattern", 4096, nullptr, 5, &ap1_task);
  return true;
}

static void ap1_stop() {
  ap1_running = false;
}

static void ap1_routes() {
  extern WebServer server;
  server.on("/api/activity pattern/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("activity pattern", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/activity pattern/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("activity pattern");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/activity pattern/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ap1_running ? 1 : 0) + ",\"count\":" + String(ap1_count) +
                    ",\"errors\":" + String(ap1_errors) + "}");
  });
}
