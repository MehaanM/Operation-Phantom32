#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_device_scan: Enumerate Zigbee device short and extended addresses
static bool m0841_running = false;
static TaskHandle_t m0841_task = nullptr;
static uint32_t m0841_count = 0;
static uint32_t m0841_errors = 0;

static void m0841_run(void *) {
  m0841_count = 0;
  m0841_errors = 0;
  while (m0841_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0841_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0841_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0841_start(const String &q) {
  if (m0841_running)
    return false;
  m0841_running = true;
  xTaskCreate(m0841_run, "zigbee_device_scan", 4096, nullptr, 5, &m0841_task);
  return true;
}

static void m0841_stop() {
  m0841_running = false;
}

static void m0841_routes() {
  extern WebServer server;
  server.on("/api/zigbee device scan/start", HTTP_POST, []() {
    bool ok = tool_start("zigbee device scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee device scan/stop", HTTP_POST, []() {
    tool_stop("zigbee device scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee device scan/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0841_running ? 1 : 0) + ",\"count\":" +
                    String(m0841_count) + ",\"errors\":" + String(m0841_errors) + "}");
  });
}
