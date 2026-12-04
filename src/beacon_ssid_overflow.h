#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_ssid_overflow: Inject beacons with SSID IEs at maximum and over-maximum length
static bool m0608_running = false;
static TaskHandle_t m0608_task = nullptr;
static uint32_t m0608_count = 0;
static uint32_t m0608_errors = 0;

static void m0608_run(void *) {
  m0608_count = 0;
  m0608_errors = 0;
  while (m0608_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0608_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0608_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0608_start(const String &q) {
  if (m0608_running)
    return false;
  m0608_running = true;
  xTaskCreate(m0608_run, "beacon_ssid_overflow", 4096, nullptr, 5, &m0608_task);
  return true;
}

static void m0608_stop() {
  m0608_running = false;
}

static void m0608_routes() {
  extern WebServer server;
  server.on("/api/beacon ssid overflow/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon ssid overflow", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon ssid overflow/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon ssid overflow");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon ssid overflow/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0608_running ? 1 : 0) + ",\"count\":" +
                    String(m0608_count) + ",\"errors\":" + String(m0608_errors) + "}");
  });
}
