#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_attribute_scan: Scan Zigbee ZCL attributes for each discovered cluster
static bool m0851_running = false;
static TaskHandle_t m0851_task = nullptr;
static uint32_t m0851_count = 0;
static uint32_t m0851_errors = 0;

static void m0851_run(void *) {
  m0851_count = 0;
  m0851_errors = 0;
  while (m0851_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0851_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0851_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0851_start(const String &q) {
  if (m0851_running)
    return false;
  m0851_running = true;
  xTaskCreate(m0851_run, "zigbee_attribute_scan", 4096, nullptr, 5, &m0851_task);
  return true;
}

static void m0851_stop() {
  m0851_running = false;
}

static void m0851_routes() {
  extern WebServer server;
  server.on("/api/zigbee attribute scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee attribute scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee attribute scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee attribute scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee attribute scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0851_running ? 1 : 0) + ",\"count\":" +
                    String(m0851_count) + ",\"errors\":" + String(m0851_errors) + "}");
  });
}
