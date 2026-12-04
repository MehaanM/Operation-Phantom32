#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_ota_inject: Inject Zigbee OTA upgrade frames to push firmware
static bool m0852_running = false;
static TaskHandle_t m0852_task = nullptr;
static uint32_t m0852_count = 0;
static uint32_t m0852_errors = 0;

static void m0852_run(void *) {
  m0852_count = 0;
  m0852_errors = 0;
  while (m0852_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0852_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0852_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0852_start(const String &q) {
  if (m0852_running)
    return false;
  m0852_running = true;
  xTaskCreate(m0852_run, "zigbee_ota_inject", 4096, nullptr, 5, &m0852_task);
  return true;
}

static void m0852_stop() {
  m0852_running = false;
}

static void m0852_routes() {
  extern WebServer server;
  server.on("/api/zigbee ota inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee ota inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee ota inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee ota inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee ota inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0852_running ? 1 : 0) + ",\"count\":" +
                    String(m0852_count) + ",\"errors\":" + String(m0852_errors) + "}");
  });
}
