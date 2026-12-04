#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wlan_manager_detect: Detect WLAN manager (NetworkManager, wpa_supplicant) from probes
static bool m0787_running = false;
static TaskHandle_t m0787_task = nullptr;
static uint32_t m0787_count = 0;
static uint32_t m0787_errors = 0;

static void m0787_run(void *) {
  m0787_count = 0;
  m0787_errors = 0;
  while (m0787_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0787_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0787_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0787_start(const String &q) {
  if (m0787_running)
    return false;
  m0787_running = true;
  xTaskCreate(m0787_run, "wlan_manager_detect", 4096, nullptr, 5, &m0787_task);
  return true;
}

static void m0787_stop() {
  m0787_running = false;
}

static void m0787_routes() {
  extern WebServer server;
  server.on("/api/wlan manager detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wlan manager detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wlan manager detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wlan manager detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wlan manager detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0787_running ? 1 : 0) + ",\"count\":" +
                    String(m0787_count) + ",\"errors\":" + String(m0787_errors) + "}");
  });
}
