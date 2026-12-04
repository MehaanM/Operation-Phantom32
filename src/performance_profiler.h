#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// performance_profiler: Real-time performance profiler for all active modules
static bool m0955_running = false;
static TaskHandle_t m0955_task = nullptr;
static uint32_t m0955_count = 0;
static uint32_t m0955_errors = 0;

static void m0955_run(void *) {
  m0955_count = 0;
  m0955_errors = 0;
  while (m0955_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0955_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0955_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0955_start(const String &q) {
  if (m0955_running)
    return false;
  m0955_running = true;
  xTaskCreate(m0955_run, "performance_profiler", 4096, nullptr, 5, &m0955_task);
  return true;
}

static void m0955_stop() {
  m0955_running = false;
}

static void m0955_routes() {
  extern WebServer server;
  server.on("/api/performance profiler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("performance profiler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/performance profiler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("performance profiler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/performance profiler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0955_running ? 1 : 0) + ",\"count\":" +
                    String(m0955_count) + ",\"errors\":" + String(m0955_errors) + "}");
  });
}
