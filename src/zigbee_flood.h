#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_flood: Flood a Zigbee network with discovery beacon requests
static bool m0839_running = false;
static TaskHandle_t m0839_task = nullptr;
static uint32_t m0839_count = 0;
static uint32_t m0839_errors = 0;

static void m0839_run(void *) {
  m0839_count = 0;
  m0839_errors = 0;
  while (m0839_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0839_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0839_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0839_start(const String &q) {
  if (m0839_running)
    return false;
  m0839_running = true;
  xTaskCreate(m0839_run, "zigbee_flood", 4096, nullptr, 5, &m0839_task);
  return true;
}

static void m0839_stop() {
  m0839_running = false;
}

static void m0839_routes() {
  extern WebServer server;
  server.on("/api/zigbee flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0839_running ? 1 : 0) + ",\"count\":" +
                    String(m0839_count) + ",\"errors\":" + String(m0839_errors) + "}");
  });
}
