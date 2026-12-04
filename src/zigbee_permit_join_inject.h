#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_permit_join_inject: Inject Permit Join frames to open the Zigbee network
static bool m0854_running = false;
static TaskHandle_t m0854_task = nullptr;
static uint32_t m0854_count = 0;
static uint32_t m0854_errors = 0;

static void m0854_run(void *) {
  m0854_count = 0;
  m0854_errors = 0;
  while (m0854_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0854_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0854_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0854_start(const String &q) {
  if (m0854_running)
    return false;
  m0854_running = true;
  xTaskCreate(m0854_run, "zigbee_permit_join_inject", 4096, nullptr, 5, &m0854_task);
  return true;
}

static void m0854_stop() {
  m0854_running = false;
}

static void m0854_routes() {
  extern WebServer server;
  server.on("/api/zigbee permit join inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee permit join inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee permit join inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee permit join inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee permit join inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0854_running ? 1 : 0) + ",\"count\":" +
                    String(m0854_count) + ",\"errors\":" + String(m0854_errors) + "}");
  });
}
