#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cpu_profiler: Profile CPU usage per task and module
static bool m0944_running = false;
static TaskHandle_t m0944_task = nullptr;
static uint32_t m0944_count = 0;
static uint32_t m0944_errors = 0;

static void m0944_run(void *) {
  m0944_count = 0;
  m0944_errors = 0;
  while (m0944_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0944_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0944_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0944_start(const String &q) {
  if (m0944_running)
    return false;
  m0944_running = true;
  xTaskCreate(m0944_run, "cpu_profiler", 4096, nullptr, 5, &m0944_task);
  return true;
}

static void m0944_stop() {
  m0944_running = false;
}

static void m0944_routes() {
  extern WebServer server;
  server.on("/api/cpu profiler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cpu profiler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cpu profiler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cpu profiler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cpu profiler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0944_running ? 1 : 0) + ",\"count\":" +
                    String(m0944_count) + ",\"errors\":" + String(m0944_errors) + "}");
  });
}
