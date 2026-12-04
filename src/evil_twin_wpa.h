#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_wpa: TKIP-based evil twin for WPA legacy testing
static bool m0628_running = false;
static TaskHandle_t m0628_task = nullptr;
static uint32_t m0628_count = 0;
static uint32_t m0628_errors = 0;

static void m0628_run(void *) {
  m0628_count = 0;
  m0628_errors = 0;
  while (m0628_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0628_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0628_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0628_start(const String &q) {
  if (m0628_running)
    return false;
  m0628_running = true;
  xTaskCreate(m0628_run, "evil_twin_wpa", 4096, nullptr, 5, &m0628_task);
  return true;
}

static void m0628_stop() {
  m0628_running = false;
}

static void m0628_routes() {
  extern WebServer server;
  server.on("/api/evil twin wpa/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin wpa", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin wpa/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin wpa");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin wpa/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0628_running ? 1 : 0) + ",\"count\":" +
                    String(m0628_count) + ",\"errors\":" + String(m0628_errors) + "}");
  });
}
