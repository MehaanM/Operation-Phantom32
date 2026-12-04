#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_key_extract: Extract Zigbee link/network keys from commissioning frames
static bool m0842_running = false;
static TaskHandle_t m0842_task = nullptr;
static uint32_t m0842_count = 0;
static uint32_t m0842_errors = 0;

static void m0842_run(void *) {
  m0842_count = 0;
  m0842_errors = 0;
  while (m0842_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0842_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0842_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0842_start(const String &q) {
  if (m0842_running)
    return false;
  m0842_running = true;
  xTaskCreate(m0842_run, "zigbee_key_extract", 4096, nullptr, 5, &m0842_task);
  return true;
}

static void m0842_stop() {
  m0842_running = false;
}

static void m0842_routes() {
  extern WebServer server;
  server.on("/api/zigbee key extract/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee key extract", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee key extract/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee key extract");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee key extract/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0842_running ? 1 : 0) + ",\"count\":" +
                    String(m0842_count) + ",\"errors\":" + String(m0842_errors) + "}");
  });
}
