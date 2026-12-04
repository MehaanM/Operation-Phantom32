#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_beacon_inject: Inject Zigbee beacon frames with crafted payload
static bool m0843_running = false;
static TaskHandle_t m0843_task = nullptr;
static uint32_t m0843_count = 0;
static uint32_t m0843_errors = 0;

static void m0843_run(void *) {
  m0843_count = 0;
  m0843_errors = 0;
  while (m0843_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0843_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0843_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0843_start(const String &q) {
  if (m0843_running)
    return false;
  m0843_running = true;
  xTaskCreate(m0843_run, "zigbee_beacon_inject", 4096, nullptr, 5, &m0843_task);
  return true;
}

static void m0843_stop() {
  m0843_running = false;
}

static void m0843_routes() {
  extern WebServer server;
  server.on("/api/zigbee beacon inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee beacon inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee beacon inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee beacon inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee beacon inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0843_running ? 1 : 0) + ",\"count\":" +
                    String(m0843_count) + ",\"errors\":" + String(m0843_errors) + "}");
  });
}
