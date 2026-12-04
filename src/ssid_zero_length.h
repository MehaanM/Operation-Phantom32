#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_zero_length: Inject zero-length SSID beacons to confuse client drivers
static bool m0637_running = false;
static TaskHandle_t m0637_task = nullptr;
static uint32_t m0637_count = 0;
static uint32_t m0637_errors = 0;

static void m0637_run(void *) {
  m0637_count = 0;
  m0637_errors = 0;
  while (m0637_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0637_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0637_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0637_start(const String &q) {
  if (m0637_running)
    return false;
  m0637_running = true;
  xTaskCreate(m0637_run, "ssid_zero_length", 4096, nullptr, 5, &m0637_task);
  return true;
}

static void m0637_stop() {
  m0637_running = false;
}

static void m0637_routes() {
  extern WebServer server;
  server.on("/api/ssid zero length/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid zero length", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid zero length/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid zero length");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid zero length/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0637_running ? 1 : 0) + ",\"count\":" +
                    String(m0637_count) + ",\"errors\":" + String(m0637_errors) + "}");
  });
}
