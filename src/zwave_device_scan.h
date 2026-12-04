#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_device_scan: Enumerate Z-Wave device IDs and device classes
static bool m0867_running = false;
static TaskHandle_t m0867_task = nullptr;
static uint32_t m0867_count = 0;
static uint32_t m0867_errors = 0;

static void m0867_run(void *) {
  m0867_count = 0;
  m0867_errors = 0;
  while (m0867_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0867_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0867_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0867_start(const String &q) {
  if (m0867_running)
    return false;
  m0867_running = true;
  xTaskCreate(m0867_run, "zwave_device_scan", 4096, nullptr, 5, &m0867_task);
  return true;
}

static void m0867_stop() {
  m0867_running = false;
}

static void m0867_routes() {
  extern WebServer server;
  server.on("/api/zwave device scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave device scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave device scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave device scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave device scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0867_running ? 1 : 0) + ",\"count\":" +
                    String(m0867_count) + ",\"errors\":" + String(m0867_errors) + "}");
  });
}
