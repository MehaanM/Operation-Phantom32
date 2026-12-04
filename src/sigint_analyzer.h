#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sigint_analyzer: Analyze SIGINT data for communication patterns
static bool sa1_running = false;
static TaskHandle_t sa1_task = nullptr;
static uint32_t sa1_count = 0;
static uint32_t sa1_errors = 0;

static void sa1_run(void *) {
  sa1_count = 0;
  sa1_errors = 0;
  while (sa1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sa1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sa1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sa1_start(const String &q) {
  if (sa1_running)
    return false;
  sa1_running = true;
  xTaskCreate(sa1_run, "sigint_analyzer", 4096, nullptr, 5, &sa1_task);
  return true;
}

static void sa1_stop() {
  sa1_running = false;
}

static void sa1_routes() {
  extern WebServer server;
  server.on("/api/sigint analyzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sigint analyzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sigint analyzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sigint analyzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sigint analyzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sa1_running ? 1 : 0) + ",\"count\":" + String(sa1_count) +
                    ",\"errors\":" + String(sa1_errors) + "}");
  });
}
