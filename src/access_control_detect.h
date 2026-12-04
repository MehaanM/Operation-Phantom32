#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// access_control_detect: Detect physical access control devices on the network
static bool m0798_running = false;
static TaskHandle_t m0798_task = nullptr;
static uint32_t m0798_count = 0;
static uint32_t m0798_errors = 0;

static void m0798_run(void *) {
  m0798_count = 0;
  m0798_errors = 0;
  while (m0798_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0798_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0798_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0798_start(const String &q) {
  if (m0798_running)
    return false;
  m0798_running = true;
  xTaskCreate(m0798_run, "access_control_detect", 4096, nullptr, 5, &m0798_task);
  return true;
}

static void m0798_stop() {
  m0798_running = false;
}

static void m0798_routes() {
  extern WebServer server;
  server.on("/api/access control detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("access control detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/access control detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("access control detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/access control detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0798_running ? 1 : 0) + ",\"count\":" +
                    String(m0798_count) + ",\"errors\":" + String(m0798_errors) + "}");
  });
}
