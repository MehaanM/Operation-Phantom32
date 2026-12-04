#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_data_inject: Inject Zigbee data frames with crafted addresses
static bool m0846_running = false;
static TaskHandle_t m0846_task = nullptr;
static uint32_t m0846_count = 0;
static uint32_t m0846_errors = 0;

static void m0846_run(void *) {
  m0846_count = 0;
  m0846_errors = 0;
  while (m0846_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0846_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0846_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0846_start(const String &q) {
  if (m0846_running)
    return false;
  m0846_running = true;
  xTaskCreate(m0846_run, "zigbee_data_inject", 4096, nullptr, 5, &m0846_task);
  return true;
}

static void m0846_stop() {
  m0846_running = false;
}

static void m0846_routes() {
  extern WebServer server;
  server.on("/api/zigbee data inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee data inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee data inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee data inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee data inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0846_running ? 1 : 0) + ",\"count\":" +
                    String(m0846_count) + ",\"errors\":" + String(m0846_errors) + "}");
  });
}
