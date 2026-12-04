#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_vht_inject: Inject beacons with crafted VHT Capabilities IE
static bool m0611_running = false;
static TaskHandle_t m0611_task = nullptr;
static uint32_t m0611_count = 0;
static uint32_t m0611_errors = 0;

static void m0611_run(void *) {
  m0611_count = 0;
  m0611_errors = 0;
  while (m0611_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0611_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0611_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0611_start(const String &q) {
  if (m0611_running)
    return false;
  m0611_running = true;
  xTaskCreate(m0611_run, "beacon_vht_inject", 4096, nullptr, 5, &m0611_task);
  return true;
}

static void m0611_stop() {
  m0611_running = false;
}

static void m0611_routes() {
  extern WebServer server;
  server.on("/api/beacon vht inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon vht inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon vht inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon vht inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon vht inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0611_running ? 1 : 0) + ",\"count\":" +
                    String(m0611_count) + ",\"errors\":" + String(m0611_errors) + "}");
  });
}
