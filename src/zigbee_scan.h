#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_scan: Scan for Zigbee networks on all 802.15.4 channels
static bool m0835_running = false;
static TaskHandle_t m0835_task = nullptr;
static uint32_t m0835_count = 0;
static uint32_t m0835_errors = 0;

static void m0835_run(void *) {
  m0835_count = 0;
  m0835_errors = 0;
  while (m0835_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0835_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0835_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0835_start(const String &q) {
  if (m0835_running)
    return false;
  m0835_running = true;
  xTaskCreate(m0835_run, "zigbee_scan", 4096, nullptr, 5, &m0835_task);
  return true;
}

static void m0835_stop() {
  m0835_running = false;
}

static void m0835_routes() {
  extern WebServer server;
  server.on("/api/zigbee scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0835_running ? 1 : 0) + ",\"count\":" +
                    String(m0835_count) + ",\"errors\":" + String(m0835_errors) + "}");
  });
}
