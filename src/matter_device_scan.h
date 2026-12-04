#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_device_scan: Enumerate Matter devices and their cluster capabilities
static bool m0826_running = false;
static TaskHandle_t m0826_task = nullptr;
static uint32_t m0826_count = 0;
static uint32_t m0826_errors = 0;

static void m0826_run(void *) {
  m0826_count = 0;
  m0826_errors = 0;
  while (m0826_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0826_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0826_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0826_start(const String &q) {
  if (m0826_running)
    return false;
  m0826_running = true;
  xTaskCreate(m0826_run, "matter_device_scan", 4096, nullptr, 5, &m0826_task);
  return true;
}

static void m0826_stop() {
  m0826_running = false;
}

static void m0826_routes() {
  extern WebServer server;
  server.on("/api/matter device scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter device scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter device scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter device scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter device scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0826_running ? 1 : 0) + ",\"count\":" +
                    String(m0826_count) + ",\"errors\":" + String(m0826_errors) + "}");
  });
}
