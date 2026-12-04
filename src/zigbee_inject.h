#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_inject: Inject Zigbee NWK/APS layer frames
static bool m0838_running = false;
static TaskHandle_t m0838_task = nullptr;
static uint32_t m0838_count = 0;
static uint32_t m0838_errors = 0;

static void m0838_run(void *) {
  m0838_count = 0;
  m0838_errors = 0;
  while (m0838_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0838_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0838_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0838_start(const String &q) {
  if (m0838_running)
    return false;
  m0838_running = true;
  xTaskCreate(m0838_run, "zigbee_inject", 4096, nullptr, 5, &m0838_task);
  return true;
}

static void m0838_stop() {
  m0838_running = false;
}

static void m0838_routes() {
  extern WebServer server;
  server.on("/api/zigbee inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0838_running ? 1 : 0) + ",\"count\":" +
                    String(m0838_count) + ",\"errors\":" + String(m0838_errors) + "}");
  });
}
