#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_scan: Scan for Matter/CHIP device advertisements over BLE/mDNS
static bool m0825_running = false;
static TaskHandle_t m0825_task = nullptr;
static uint32_t m0825_count = 0;
static uint32_t m0825_errors = 0;

static void m0825_run(void *) {
  m0825_count = 0;
  m0825_errors = 0;
  while (m0825_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0825_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0825_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0825_start(const String &q) {
  if (m0825_running)
    return false;
  m0825_running = true;
  xTaskCreate(m0825_run, "matter_scan", 4096, nullptr, 5, &m0825_task);
  return true;
}

static void m0825_stop() {
  m0825_running = false;
}

static void m0825_routes() {
  extern WebServer server;
  server.on("/api/matter scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0825_running ? 1 : 0) + ",\"count\":" +
                    String(m0825_count) + ",\"errors\":" + String(m0825_errors) + "}");
  });
}
