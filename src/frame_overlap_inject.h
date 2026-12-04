#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_overlap_inject: Inject overlapping frames to test AP buffer management
static bool m0755_running = false;
static TaskHandle_t m0755_task = nullptr;
static uint32_t m0755_count = 0;
static uint32_t m0755_errors = 0;

static void m0755_run(void *) {
  m0755_count = 0;
  m0755_errors = 0;
  while (m0755_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0755_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0755_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0755_start(const String &q) {
  if (m0755_running)
    return false;
  m0755_running = true;
  xTaskCreate(m0755_run, "frame_overlap_inject", 4096, nullptr, 5, &m0755_task);
  return true;
}

static void m0755_stop() {
  m0755_running = false;
}

static void m0755_routes() {
  extern WebServer server;
  server.on("/api/frame overlap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame overlap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame overlap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame overlap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame overlap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0755_running ? 1 : 0) + ",\"count\":" +
                    String(m0755_count) + ",\"errors\":" + String(m0755_errors) + "}");
  });
}
