#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_key_extract: Extract Thread master key from commissioning frames
static bool m0823_running = false;
static TaskHandle_t m0823_task = nullptr;
static uint32_t m0823_count = 0;
static uint32_t m0823_errors = 0;

static void m0823_run(void *) {
  m0823_count = 0;
  m0823_errors = 0;
  while (m0823_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0823_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0823_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0823_start(const String &q) {
  if (m0823_running)
    return false;
  m0823_running = true;
  xTaskCreate(m0823_run, "thread_key_extract", 4096, nullptr, 5, &m0823_task);
  return true;
}

static void m0823_stop() {
  m0823_running = false;
}

static void m0823_routes() {
  extern WebServer server;
  server.on("/api/thread key extract/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread key extract", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread key extract/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread key extract");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread key extract/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0823_running ? 1 : 0) + ",\"count\":" +
                    String(m0823_count) + ",\"errors\":" + String(m0823_errors) + "}");
  });
}
