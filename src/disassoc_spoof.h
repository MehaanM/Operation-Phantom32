#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// disassoc_spoof: Spoof disassociation frames with arbitrary reason codes
static bool m0601_running = false;
static TaskHandle_t m0601_task = nullptr;
static uint32_t m0601_count = 0;
static uint32_t m0601_errors = 0;

static void m0601_run(void *) {
  m0601_count = 0;
  m0601_errors = 0;
  while (m0601_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0601_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0601_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0601_start(const String &q) {
  if (m0601_running)
    return false;
  m0601_running = true;
  xTaskCreate(m0601_run, "disassoc_spoof", 4096, nullptr, 5, &m0601_task);
  return true;
}

static void m0601_stop() {
  m0601_running = false;
}

static void m0601_routes() {
  extern WebServer server;
  server.on("/api/disassoc spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("disassoc spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/disassoc spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("disassoc spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/disassoc spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0601_running ? 1 : 0) + ",\"count\":" +
                    String(m0601_count) + ",\"errors\":" + String(m0601_errors) + "}");
  });
}
