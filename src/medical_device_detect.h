#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// medical_device_detect: Detect medical WiFi devices from probe and cert signatures
static bool m0795_running = false;
static TaskHandle_t m0795_task = nullptr;
static uint32_t m0795_count = 0;
static uint32_t m0795_errors = 0;

static void m0795_run(void *) {
  m0795_count = 0;
  m0795_errors = 0;
  while (m0795_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0795_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0795_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0795_start(const String &q) {
  if (m0795_running)
    return false;
  m0795_running = true;
  xTaskCreate(m0795_run, "medical_device_detect", 4096, nullptr, 5, &m0795_task);
  return true;
}

static void m0795_stop() {
  m0795_running = false;
}

static void m0795_routes() {
  extern WebServer server;
  server.on("/api/medical device detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("medical device detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/medical device detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("medical device detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/medical device detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0795_running ? 1 : 0) + ",\"count\":" +
                    String(m0795_count) + ",\"errors\":" + String(m0795_errors) + "}");
  });
}
