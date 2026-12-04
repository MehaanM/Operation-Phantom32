#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_cluster_scan: Enumerate Zigbee ZCL cluster IDs on target devices
static bool m0850_running = false;
static TaskHandle_t m0850_task = nullptr;
static uint32_t m0850_count = 0;
static uint32_t m0850_errors = 0;

static void m0850_run(void *) {
  m0850_count = 0;
  m0850_errors = 0;
  while (m0850_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0850_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0850_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0850_start(const String &q) {
  if (m0850_running)
    return false;
  m0850_running = true;
  xTaskCreate(m0850_run, "zigbee_cluster_scan", 4096, nullptr, 5, &m0850_task);
  return true;
}

static void m0850_stop() {
  m0850_running = false;
}

static void m0850_routes() {
  extern WebServer server;
  server.on("/api/zigbee cluster scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee cluster scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee cluster scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee cluster scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee cluster scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0850_running ? 1 : 0) + ",\"count\":" +
                    String(m0850_count) + ",\"errors\":" + String(m0850_errors) + "}");
  });
}
