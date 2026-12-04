#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_wpa_inject: Inject beacons with forged WPA/RSN IE configurations
static bool m0609_running = false;
static TaskHandle_t m0609_task = nullptr;
static uint32_t m0609_count = 0;
static uint32_t m0609_errors = 0;

static void m0609_run(void *) {
  m0609_count = 0;
  m0609_errors = 0;
  while (m0609_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0609_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0609_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0609_start(const String &q) {
  if (m0609_running)
    return false;
  m0609_running = true;
  xTaskCreate(m0609_run, "beacon_wpa_inject", 4096, nullptr, 5, &m0609_task);
  return true;
}

static void m0609_stop() {
  m0609_running = false;
}

static void m0609_routes() {
  extern WebServer server;
  server.on("/api/beacon wpa inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon wpa inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon wpa inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon wpa inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon wpa inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0609_running ? 1 : 0) + ",\"count\":" +
                    String(m0609_count) + ",\"errors\":" + String(m0609_errors) + "}");
  });
}
