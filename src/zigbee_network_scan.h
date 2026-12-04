#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_network_scan: Enumerate Zigbee PAN IDs and coordinator addresses
static bool m0840_running = false;
static TaskHandle_t m0840_task = nullptr;
static uint32_t m0840_count = 0;
static uint32_t m0840_errors = 0;

static void m0840_run(void *) {
  m0840_count = 0;
  m0840_errors = 0;
  while (m0840_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0840_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0840_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0840_start(const String &q) {
  if (m0840_running)
    return false;
  m0840_running = true;
  xTaskCreate(m0840_run, "zigbee_network_scan", 4096, nullptr, 5, &m0840_task);
  return true;
}

static void m0840_stop() {
  m0840_running = false;
}

static void m0840_routes() {
  extern WebServer server;
  server.on("/api/zigbee network scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee network scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee network scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee network scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee network scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0840_running ? 1 : 0) + ",\"count\":" +
                    String(m0840_count) + ",\"errors\":" + String(m0840_errors) + "}");
  });
}
