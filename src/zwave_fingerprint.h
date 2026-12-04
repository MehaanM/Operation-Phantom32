#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_fingerprint: Fingerprint Z-Wave device manufacturers and firmware
static bool m0877_running = false;
static TaskHandle_t m0877_task = nullptr;
static uint32_t m0877_count = 0;
static uint32_t m0877_errors = 0;

static void m0877_run(void *) {
  m0877_count = 0;
  m0877_errors = 0;
  while (m0877_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0877_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0877_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0877_start(const String &q) {
  if (m0877_running)
    return false;
  m0877_running = true;
  xTaskCreate(m0877_run, "zwave_fingerprint", 4096, nullptr, 5, &m0877_task);
  return true;
}

static void m0877_stop() {
  m0877_running = false;
}

static void m0877_routes() {
  extern WebServer server;
  server.on("/api/zwave fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0877_running ? 1 : 0) + ",\"count\":" +
                    String(m0877_count) + ",\"errors\":" + String(m0877_errors) + "}");
  });
}
