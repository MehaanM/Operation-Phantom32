#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// karma_wpa2: Karma attack specifically targeting WPA2-Personal probers
static bool m0631_running = false;
static TaskHandle_t m0631_task = nullptr;
static uint32_t m0631_count = 0;
static uint32_t m0631_errors = 0;

static void m0631_run(void *) {
  m0631_count = 0;
  m0631_errors = 0;
  while (m0631_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0631_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0631_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0631_start(const String &q) {
  if (m0631_running)
    return false;
  m0631_running = true;
  xTaskCreate(m0631_run, "karma_wpa2", 4096, nullptr, 5, &m0631_task);
  return true;
}

static void m0631_stop() {
  m0631_running = false;
}

static void m0631_routes() {
  extern WebServer server;
  server.on("/api/karma wpa2/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("karma wpa2", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/karma wpa2/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("karma wpa2");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/karma wpa2/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0631_running ? 1 : 0) + ",\"count\":" +
                    String(m0631_count) + ",\"errors\":" + String(m0631_errors) + "}");
  });
}
