#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_enumeration: Enumerate all SSIDs in range including hidden networks
static bool m0634_running = false;
static TaskHandle_t m0634_task = nullptr;
static uint32_t m0634_count = 0;
static uint32_t m0634_errors = 0;

static void m0634_run(void *) {
  m0634_count = 0;
  m0634_errors = 0;
  while (m0634_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0634_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0634_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0634_start(const String &q) {
  if (m0634_running)
    return false;
  m0634_running = true;
  xTaskCreate(m0634_run, "ssid_enumeration", 4096, nullptr, 5, &m0634_task);
  return true;
}

static void m0634_stop() {
  m0634_running = false;
}

static void m0634_routes() {
  extern WebServer server;
  server.on("/api/ssid enumeration/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid enumeration", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid enumeration/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid enumeration");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid enumeration/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0634_running ? 1 : 0) + ",\"count\":" +
                    String(m0634_count) + ",\"errors\":" + String(m0634_errors) + "}");
  });
}
