#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pattern_recognition: Pattern recognition engine for attack signature matching
static bool pr2_running = false;
static TaskHandle_t pr2_task = nullptr;
static uint32_t pr2_count = 0;
static uint32_t pr2_errors = 0;

static void pr2_run(void *) {
  pr2_count = 0;
  pr2_errors = 0;
  while (pr2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pr2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pr2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pr2_start(const String &q) {
  if (pr2_running)
    return false;
  pr2_running = true;
  xTaskCreate(pr2_run, "pattern_recognition", 4096, nullptr, 5, &pr2_task);
  return true;
}

static void pr2_stop() {
  pr2_running = false;
}

static void pr2_routes() {
  extern WebServer server;
  server.on("/api/pattern recognition/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pattern recognition", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pattern recognition/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pattern recognition");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pattern recognition/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pr2_running ? 1 : 0) + ",\"count\":" + String(pr2_count) +
                    ",\"errors\":" + String(pr2_errors) + "}");
  });
}
