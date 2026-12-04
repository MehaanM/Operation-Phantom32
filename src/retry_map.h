#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// retry_map: Map retry rates across all observed transmitters
static bool m0893_running = false;
static TaskHandle_t m0893_task = nullptr;
static uint32_t m0893_count = 0;
static uint32_t m0893_errors = 0;

static void m0893_run(void *) {
  m0893_count = 0;
  m0893_errors = 0;
  while (m0893_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0893_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0893_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0893_start(const String &q) {
  if (m0893_running)
    return false;
  m0893_running = true;
  xTaskCreate(m0893_run, "retry_map", 4096, nullptr, 5, &m0893_task);
  return true;
}

static void m0893_stop() {
  m0893_running = false;
}

static void m0893_routes() {
  extern WebServer server;
  server.on("/api/retry map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("retry map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/retry map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("retry map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/retry map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0893_running ? 1 : 0) + ",\"count\":" +
                    String(m0893_count) + ",\"errors\":" + String(m0893_errors) + "}");
  });
}
