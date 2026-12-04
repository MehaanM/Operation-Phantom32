#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// memory_pool: Custom memory pool manager for fragmentation reduction
static bool m0956_running = false;
static TaskHandle_t m0956_task = nullptr;
static uint32_t m0956_count = 0;
static uint32_t m0956_errors = 0;

static void m0956_run(void *) {
  m0956_count = 0;
  m0956_errors = 0;
  while (m0956_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0956_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0956_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0956_start(const String &q) {
  if (m0956_running)
    return false;
  m0956_running = true;
  xTaskCreate(m0956_run, "memory_pool", 4096, nullptr, 5, &m0956_task);
  return true;
}

static void m0956_stop() {
  m0956_running = false;
}

static void m0956_routes() {
  extern WebServer server;
  server.on("/api/memory pool/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("memory pool", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/memory pool/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("memory pool");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/memory pool/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0956_running ? 1 : 0) + ",\"count\":" +
                    String(m0956_count) + ",\"errors\":" + String(m0956_errors) + "}");
  });
}
