#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// heap_tracker: Track heap usage over time per module
static bool m0942_running = false;
static TaskHandle_t m0942_task = nullptr;
static uint32_t m0942_count = 0;
static uint32_t m0942_errors = 0;

static void m0942_run(void *) {
  m0942_count = 0;
  m0942_errors = 0;
  while (m0942_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0942_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0942_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0942_start(const String &q) {
  if (m0942_running)
    return false;
  m0942_running = true;
  xTaskCreate(m0942_run, "heap_tracker", 4096, nullptr, 5, &m0942_task);
  return true;
}

static void m0942_stop() {
  m0942_running = false;
}

static void m0942_routes() {
  extern WebServer server;
  server.on("/api/heap tracker/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("heap tracker", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/heap tracker/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("heap tracker");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/heap tracker/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0942_running ? 1 : 0) + ",\"count\":" +
                    String(m0942_count) + ",\"errors\":" + String(m0942_errors) + "}");
  });
}
