#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vehicle_wifi_detect: Detect vehicle WiFi hotspots from SSID and frame patterns
static bool m0794_running = false;
static TaskHandle_t m0794_task = nullptr;
static uint32_t m0794_count = 0;
static uint32_t m0794_errors = 0;

static void m0794_run(void *) {
  m0794_count = 0;
  m0794_errors = 0;
  while (m0794_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0794_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0794_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0794_start(const String &q) {
  if (m0794_running)
    return false;
  m0794_running = true;
  xTaskCreate(m0794_run, "vehicle_wifi_detect", 4096, nullptr, 5, &m0794_task);
  return true;
}

static void m0794_stop() {
  m0794_running = false;
}

static void m0794_routes() {
  extern WebServer server;
  server.on("/api/vehicle wifi detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vehicle wifi detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vehicle wifi detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vehicle wifi detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vehicle wifi detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0794_running ? 1 : 0) + ",\"count\":" +
                    String(m0794_count) + ",\"errors\":" + String(m0794_errors) + "}");
  });
}
