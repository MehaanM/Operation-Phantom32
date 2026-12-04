#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_sniffer: Passive Zigbee/802.15.4 traffic sniffer
static bool m0836_running = false;
static TaskHandle_t m0836_task = nullptr;
static uint32_t m0836_count = 0;
static uint32_t m0836_errors = 0;

static void m0836_run(void *) {
  m0836_count = 0;
  m0836_errors = 0;
  while (m0836_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0836_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0836_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0836_start(const String &q) {
  if (m0836_running)
    return false;
  m0836_running = true;
  xTaskCreate(m0836_run, "zigbee_sniffer", 4096, nullptr, 5, &m0836_task);
  return true;
}

static void m0836_stop() {
  m0836_running = false;
}

static void m0836_routes() {
  extern WebServer server;
  server.on("/api/zigbee sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0836_running ? 1 : 0) + ",\"count\":" +
                    String(m0836_count) + ",\"errors\":" + String(m0836_errors) + "}");
  });
}
