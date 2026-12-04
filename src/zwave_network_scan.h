#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_network_scan: Enumerate Z-Wave network IDs and node addresses
static bool m0866_running = false;
static TaskHandle_t m0866_task = nullptr;
static uint32_t m0866_count = 0;
static uint32_t m0866_errors = 0;

static void m0866_run(void *) {
  m0866_count = 0;
  m0866_errors = 0;
  while (m0866_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0866_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0866_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0866_start(const String &q) {
  if (m0866_running)
    return false;
  m0866_running = true;
  xTaskCreate(m0866_run, "zwave_network_scan", 4096, nullptr, 5, &m0866_task);
  return true;
}

static void m0866_stop() {
  m0866_running = false;
}

static void m0866_routes() {
  extern WebServer server;
  server.on("/api/zwave network scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave network scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave network scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave network scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave network scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0866_running ? 1 : 0) + ",\"count\":" +
                    String(m0866_count) + ",\"errors\":" + String(m0866_errors) + "}");
  });
}
