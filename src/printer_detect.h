#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// printer_detect: Detect network printers from mDNS and probe patterns
static bool m0791_running = false;
static TaskHandle_t m0791_task = nullptr;
static uint32_t m0791_count = 0;
static uint32_t m0791_errors = 0;

static void m0791_run(void *) {
  m0791_count = 0;
  m0791_errors = 0;
  while (m0791_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0791_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0791_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0791_start(const String &q) {
  if (m0791_running)
    return false;
  m0791_running = true;
  xTaskCreate(m0791_run, "printer_detect", 4096, nullptr, 5, &m0791_task);
  return true;
}

static void m0791_stop() {
  m0791_running = false;
}

static void m0791_routes() {
  extern WebServer server;
  server.on("/api/printer detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("printer detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/printer detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("printer detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/printer detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0791_running ? 1 : 0) + ",\"count\":" +
                    String(m0791_count) + ",\"errors\":" + String(m0791_errors) + "}");
  });
}
