#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_frequency_hop: Track Zigbee frequency hopping across 802.15.4 channels
static bool m0856_running = false;
static TaskHandle_t m0856_task = nullptr;
static uint32_t m0856_count = 0;
static uint32_t m0856_errors = 0;

static void m0856_run(void *) {
  m0856_count = 0;
  m0856_errors = 0;
  while (m0856_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0856_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0856_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0856_start(const String &q) {
  if (m0856_running)
    return false;
  m0856_running = true;
  xTaskCreate(m0856_run, "zigbee_frequency_hop", 4096, nullptr, 5, &m0856_task);
  return true;
}

static void m0856_stop() {
  m0856_running = false;
}

static void m0856_routes() {
  extern WebServer server;
  server.on("/api/zigbee frequency hop/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee frequency hop", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee frequency hop/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee frequency hop");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee frequency hop/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0856_running ? 1 : 0) + ",\"count\":" +
                    String(m0856_count) + ",\"errors\":" + String(m0856_errors) + "}");
  });
}
