#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// error_rate_map: Map frame error rates per AP and station
static bool m0894_running = false;
static TaskHandle_t m0894_task = nullptr;
static uint32_t m0894_count = 0;
static uint32_t m0894_errors = 0;

static void m0894_run(void *) {
  m0894_count = 0;
  m0894_errors = 0;
  while (m0894_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0894_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0894_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0894_start(const String &q) {
  if (m0894_running)
    return false;
  m0894_running = true;
  xTaskCreate(m0894_run, "error_rate_map", 4096, nullptr, 5, &m0894_task);
  return true;
}

static void m0894_stop() {
  m0894_running = false;
}

static void m0894_routes() {
  extern WebServer server;
  server.on("/api/error rate map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("error rate map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/error rate map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("error rate map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/error rate map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0894_running ? 1 : 0) + ",\"count\":" +
                    String(m0894_count) + ",\"errors\":" + String(m0894_errors) + "}");
  });
}
