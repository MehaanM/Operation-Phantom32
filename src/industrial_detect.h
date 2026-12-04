#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// industrial_detect: Detect industrial WiFi devices from protocol signatures
static bool m0796_running = false;
static TaskHandle_t m0796_task = nullptr;
static uint32_t m0796_count = 0;
static uint32_t m0796_errors = 0;

static void m0796_run(void *) {
  m0796_count = 0;
  m0796_errors = 0;
  while (m0796_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0796_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0796_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0796_start(const String &q) {
  if (m0796_running)
    return false;
  m0796_running = true;
  xTaskCreate(m0796_run, "industrial_detect", 4096, nullptr, 5, &m0796_task);
  return true;
}

static void m0796_stop() {
  m0796_running = false;
}

static void m0796_routes() {
  extern WebServer server;
  server.on("/api/industrial detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("industrial detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/industrial detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("industrial detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/industrial detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0796_running ? 1 : 0) + ",\"count\":" +
                    String(m0796_count) + ",\"errors\":" + String(m0796_errors) + "}");
  });
}
