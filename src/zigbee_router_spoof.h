#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_router_spoof: Spoof a Zigbee router to intercept mesh traffic
static bool m0849_running = false;
static TaskHandle_t m0849_task = nullptr;
static uint32_t m0849_count = 0;
static uint32_t m0849_errors = 0;

static void m0849_run(void *) {
  m0849_count = 0;
  m0849_errors = 0;
  while (m0849_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0849_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0849_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0849_start(const String &q) {
  if (m0849_running)
    return false;
  m0849_running = true;
  xTaskCreate(m0849_run, "zigbee_router_spoof", 4096, nullptr, 5, &m0849_task);
  return true;
}

static void m0849_stop() {
  m0849_running = false;
}

static void m0849_routes() {
  extern WebServer server;
  server.on("/api/zigbee router spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee router spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee router spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee router spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee router spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0849_running ? 1 : 0) + ",\"count\":" +
                    String(m0849_count) + ",\"errors\":" + String(m0849_errors) + "}");
  });
}
