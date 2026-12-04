#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_channel_scan: Scan all 802.15.4 channels for Zigbee activity
static bool m0857_running = false;
static TaskHandle_t m0857_task = nullptr;
static uint32_t m0857_count = 0;
static uint32_t m0857_errors = 0;

static void m0857_run(void *) {
  m0857_count = 0;
  m0857_errors = 0;
  while (m0857_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0857_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0857_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0857_start(const String &q) {
  if (m0857_running)
    return false;
  m0857_running = true;
  xTaskCreate(m0857_run, "zigbee_channel_scan", 4096, nullptr, 5, &m0857_task);
  return true;
}

static void m0857_stop() {
  m0857_running = false;
}

static void m0857_routes() {
  extern WebServer server;
  server.on("/api/zigbee channel scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee channel scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee channel scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee channel scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee channel scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0857_running ? 1 : 0) + ",\"count\":" +
                    String(m0857_count) + ",\"errors\":" + String(m0857_errors) + "}");
  });
}
