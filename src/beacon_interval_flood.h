#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_interval_flood: Flood channel with beacons at minimum possible interval
static bool m0607_running = false;
static TaskHandle_t m0607_task = nullptr;
static uint32_t m0607_count = 0;
static uint32_t m0607_errors = 0;

static void m0607_run(void *) {
  m0607_count = 0;
  m0607_errors = 0;
  while (m0607_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0607_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0607_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0607_start(const String &q) {
  if (m0607_running)
    return false;
  m0607_running = true;
  xTaskCreate(m0607_run, "beacon_interval_flood", 4096, nullptr, 5, &m0607_task);
  return true;
}

static void m0607_stop() {
  m0607_running = false;
}

static void m0607_routes() {
  extern WebServer server;
  server.on("/api/beacon interval flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon interval flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon interval flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon interval flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon interval flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0607_running ? 1 : 0) + ",\"count\":" +
                    String(m0607_count) + ",\"errors\":" + String(m0607_errors) + "}");
  });
}
