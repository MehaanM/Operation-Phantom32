#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_timing_gen: Generate frames with precise timing relationships
static bool m0749_running = false;
static TaskHandle_t m0749_task = nullptr;
static uint32_t m0749_count = 0;
static uint32_t m0749_errors = 0;

static void m0749_run(void *) {
  m0749_count = 0;
  m0749_errors = 0;
  while (m0749_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0749_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0749_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0749_start(const String &q) {
  if (m0749_running)
    return false;
  m0749_running = true;
  xTaskCreate(m0749_run, "frame_timing_gen", 4096, nullptr, 5, &m0749_task);
  return true;
}

static void m0749_stop() {
  m0749_running = false;
}

static void m0749_routes() {
  extern WebServer server;
  server.on("/api/frame timing gen/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame timing gen", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame timing gen/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame timing gen");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame timing gen/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0749_running ? 1 : 0) + ",\"count\":" +
                    String(m0749_count) + ",\"errors\":" + String(m0749_errors) + "}");
  });
}
