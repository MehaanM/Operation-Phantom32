#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// iot_model_detect: Identify specific IoT device models from WiFi signatures
static bool m0788_running = false;
static TaskHandle_t m0788_task = nullptr;
static uint32_t m0788_count = 0;
static uint32_t m0788_errors = 0;

static void m0788_run(void *) {
  m0788_count = 0;
  m0788_errors = 0;
  while (m0788_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0788_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0788_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0788_start(const String &q) {
  if (m0788_running)
    return false;
  m0788_running = true;
  xTaskCreate(m0788_run, "iot_model_detect", 4096, nullptr, 5, &m0788_task);
  return true;
}

static void m0788_stop() {
  m0788_running = false;
}

static void m0788_routes() {
  extern WebServer server;
  server.on("/api/iot model detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("iot model detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/iot model detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("iot model detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/iot model detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0788_running ? 1 : 0) + ",\"count\":" +
                    String(m0788_count) + ",\"errors\":" + String(m0788_errors) + "}");
  });
}
