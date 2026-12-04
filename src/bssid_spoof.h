#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bssid_spoof: Spoof a target BSSID on a different channel
static bool m0640_running = false;
static TaskHandle_t m0640_task = nullptr;
static uint32_t m0640_count = 0;
static uint32_t m0640_errors = 0;

static void m0640_run(void *) {
  m0640_count = 0;
  m0640_errors = 0;
  while (m0640_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0640_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0640_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0640_start(const String &q) {
  if (m0640_running)
    return false;
  m0640_running = true;
  xTaskCreate(m0640_run, "bssid_spoof", 4096, nullptr, 5, &m0640_task);
  return true;
}

static void m0640_stop() {
  m0640_running = false;
}

static void m0640_routes() {
  extern WebServer server;
  server.on("/api/bssid spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bssid spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bssid spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bssid spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bssid spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0640_running ? 1 : 0) + ",\"count\":" +
                    String(m0640_count) + ",\"errors\":" + String(m0640_errors) + "}");
  });
}
