#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sigint_reporter: Generate SIGINT intelligence reports
static bool sr3_running = false;
static TaskHandle_t sr3_task = nullptr;
static uint32_t sr3_count = 0;
static uint32_t sr3_errors = 0;

static void sr3_run(void *) {
  sr3_count = 0;
  sr3_errors = 0;
  while (sr3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sr3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sr3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sr3_start(const String &q) {
  if (sr3_running)
    return false;
  sr3_running = true;
  xTaskCreate(sr3_run, "sigint_reporter", 4096, nullptr, 5, &sr3_task);
  return true;
}

static void sr3_stop() {
  sr3_running = false;
}

static void sr3_routes() {
  extern WebServer server;
  server.on("/api/sigint reporter/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sigint reporter", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sigint reporter/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sigint reporter");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sigint reporter/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sr3_running ? 1 : 0) + ",\"count\":" + String(sr3_count) +
                    ",\"errors\":" + String(sr3_errors) + "}");
  });
}
