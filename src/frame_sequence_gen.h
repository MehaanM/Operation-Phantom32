#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_sequence_gen: Generate valid sequential frame sequences for testing
static bool m0748_running = false;
static TaskHandle_t m0748_task = nullptr;
static uint32_t m0748_count = 0;
static uint32_t m0748_errors = 0;

static void m0748_run(void *) {
  m0748_count = 0;
  m0748_errors = 0;
  while (m0748_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0748_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0748_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0748_start(const String &q) {
  if (m0748_running)
    return false;
  m0748_running = true;
  xTaskCreate(m0748_run, "frame_sequence_gen", 4096, nullptr, 5, &m0748_task);
  return true;
}

static void m0748_stop() {
  m0748_running = false;
}

static void m0748_routes() {
  extern WebServer server;
  server.on("/api/frame sequence gen/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame sequence gen", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame sequence gen/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame sequence gen");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame sequence gen/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0748_running ? 1 : 0) + ",\"count\":" +
                    String(m0748_count) + ",\"errors\":" + String(m0748_errors) + "}");
  });
}
