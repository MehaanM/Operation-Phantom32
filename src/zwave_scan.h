#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_scan: Scan for Z-Wave networks on 868/908/916 MHz
static bool m0861_running = false;
static TaskHandle_t m0861_task = nullptr;
static uint32_t m0861_count = 0;
static uint32_t m0861_errors = 0;

static void m0861_run(void *) {
  m0861_count = 0;
  m0861_errors = 0;
  while (m0861_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0861_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0861_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0861_start(const String &q) {
  if (m0861_running)
    return false;
  m0861_running = true;
  xTaskCreate(m0861_run, "zwave_scan", 4096, nullptr, 5, &m0861_task);
  return true;
}

static void m0861_stop() {
  m0861_running = false;
}

static void m0861_routes() {
  extern WebServer server;
  server.on("/api/zwave scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0861_running ? 1 : 0) + ",\"count\":" +
                    String(m0861_count) + ",\"errors\":" + String(m0861_errors) + "}");
  });
}
