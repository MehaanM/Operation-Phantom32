#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// driver_detect: Detect WiFi driver version from frame timing patterns
static bool m0782_running = false;
static TaskHandle_t m0782_task = nullptr;
static uint32_t m0782_count = 0;
static uint32_t m0782_errors = 0;

static void m0782_run(void *) {
  m0782_count = 0;
  m0782_errors = 0;
  while (m0782_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0782_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0782_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0782_start(const String &q) {
  if (m0782_running)
    return false;
  m0782_running = true;
  xTaskCreate(m0782_run, "driver_detect", 4096, nullptr, 5, &m0782_task);
  return true;
}

static void m0782_stop() {
  m0782_running = false;
}

static void m0782_routes() {
  extern WebServer server;
  server.on("/api/driver detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("driver detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/driver detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("driver detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/driver detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0782_running ? 1 : 0) + ",\"count\":" +
                    String(m0782_count) + ",\"errors\":" + String(m0782_errors) + "}");
  });
}
