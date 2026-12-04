#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa2_enterprise_dict: Dictionary attack on WPA2 Enterprise PEAP credentials
static bool m0801_running = false;
static TaskHandle_t m0801_task = nullptr;
static uint32_t m0801_count = 0;
static uint32_t m0801_errors = 0;

static void m0801_run(void *) {
  m0801_count = 0;
  m0801_errors = 0;
  while (m0801_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0801_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0801_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0801_start(const String &q) {
  if (m0801_running)
    return false;
  m0801_running = true;
  xTaskCreate(m0801_run, "wpa2_enterprise_dict", 4096, nullptr, 5, &m0801_task);
  return true;
}

static void m0801_stop() {
  m0801_running = false;
}

static void m0801_routes() {
  extern WebServer server;
  server.on("/api/wpa2 enterprise dict/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa2 enterprise dict", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa2 enterprise dict/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa2 enterprise dict");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa2 enterprise dict/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0801_running ? 1 : 0) + ",\"count\":" +
                    String(m0801_count) + ",\"errors\":" + String(m0801_errors) + "}");
  });
}
