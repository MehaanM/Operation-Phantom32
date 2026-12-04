#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_lock_detect: Detect WPS lockout after failed PIN attempts
static bool m0707_running = false;
static TaskHandle_t m0707_task = nullptr;
static uint32_t m0707_count = 0;
static uint32_t m0707_errors = 0;

static void m0707_run(void *) {
  m0707_count = 0;
  m0707_errors = 0;
  while (m0707_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0707_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0707_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0707_start(const String &q) {
  if (m0707_running)
    return false;
  m0707_running = true;
  xTaskCreate(m0707_run, "wps_lock_detect", 4096, nullptr, 5, &m0707_task);
  return true;
}

static void m0707_stop() {
  m0707_running = false;
}

static void m0707_routes() {
  extern WebServer server;
  server.on("/api/wps lock detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps lock detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps lock detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps lock detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps lock detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0707_running ? 1 : 0) + ",\"count\":" +
                    String(m0707_count) + ",\"errors\":" + String(m0707_errors) + "}");
  });
}
