#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_mesh_map: Map Zigbee mesh routing topology
static bool m0860_running = false;
static TaskHandle_t m0860_task = nullptr;
static uint32_t m0860_count = 0;
static uint32_t m0860_errors = 0;

static void m0860_run(void *) {
  m0860_count = 0;
  m0860_errors = 0;
  while (m0860_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0860_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0860_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0860_start(const String &q) {
  if (m0860_running)
    return false;
  m0860_running = true;
  xTaskCreate(m0860_run, "zigbee_mesh_map", 4096, nullptr, 5, &m0860_task);
  return true;
}

static void m0860_stop() {
  m0860_running = false;
}

static void m0860_routes() {
  extern WebServer server;
  server.on("/api/zigbee mesh map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee mesh map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee mesh map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee mesh map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee mesh map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0860_running ? 1 : 0) + ",\"count\":" +
                    String(m0860_count) + ",\"errors\":" + String(m0860_errors) + "}");
  });
}
