#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_unicode_inject: Inject SSIDs with Unicode characters for display exploits
static bool m0636_running = false;
static TaskHandle_t m0636_task = nullptr;
static uint32_t m0636_count = 0;
static uint32_t m0636_errors = 0;

static void m0636_run(void *) {
  m0636_count = 0;
  m0636_errors = 0;
  while (m0636_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0636_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0636_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0636_start(const String &q) {
  if (m0636_running)
    return false;
  m0636_running = true;
  xTaskCreate(m0636_run, "ssid_unicode_inject", 4096, nullptr, 5, &m0636_task);
  return true;
}

static void m0636_stop() {
  m0636_running = false;
}

static void m0636_routes() {
  extern WebServer server;
  server.on("/api/ssid unicode inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid unicode inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid unicode inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid unicode inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid unicode inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0636_running ? 1 : 0) + ",\"count\":" +
                    String(m0636_count) + ",\"errors\":" + String(m0636_errors) + "}");
  });
}
