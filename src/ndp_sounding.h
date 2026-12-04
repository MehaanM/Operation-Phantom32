#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ndp_sounding: NDP-based channel sounding for CSI extraction
static bool m0885_running = false;
static TaskHandle_t m0885_task = nullptr;
static uint32_t m0885_count = 0;
static uint32_t m0885_errors = 0;

static void m0885_run(void *) {
  m0885_count = 0;
  m0885_errors = 0;
  while (m0885_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0885_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0885_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0885_start(const String &q) {
  if (m0885_running)
    return false;
  m0885_running = true;
  xTaskCreate(m0885_run, "ndp_sounding", 4096, nullptr, 5, &m0885_task);
  return true;
}

static void m0885_stop() {
  m0885_running = false;
}

static void m0885_routes() {
  extern WebServer server;
  server.on("/api/ndp sounding/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ndp sounding", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ndp sounding/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ndp sounding");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ndp sounding/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0885_running ? 1 : 0) + ",\"count\":" +
                    String(m0885_count) + ",\"errors\":" + String(m0885_errors) + "}");
  });
}
