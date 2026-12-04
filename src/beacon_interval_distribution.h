#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_interval_distribution: Beacon interval distribution across observed APs
static bool m0905_running = false;
static TaskHandle_t m0905_task = nullptr;
static uint32_t m0905_count = 0;
static uint32_t m0905_errors = 0;

static void m0905_run(void *) {
  m0905_count = 0;
  m0905_errors = 0;
  while (m0905_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0905_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0905_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0905_start(const String &q) {
  if (m0905_running)
    return false;
  m0905_running = true;
  xTaskCreate(m0905_run, "beacon_interval_distribution", 4096, nullptr, 5, &m0905_task);
  return true;
}

static void m0905_stop() {
  m0905_running = false;
}

static void m0905_routes() {
  extern WebServer server;
  server.on("/api/beacon interval distribution/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon interval distribution", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon interval distribution/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon interval distribution");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon interval distribution/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0905_running ? 1 : 0) + ",\"count\":" +
                    String(m0905_count) + ",\"errors\":" + String(m0905_errors) + "}");
  });
}
