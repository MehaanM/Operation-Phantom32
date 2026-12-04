#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_sniffer_data: Dedicated BLE data channel sniffer
static bool bsd_running = false;
static TaskHandle_t bsd_task = nullptr;
static uint32_t bsd_count = 0;
static uint32_t bsd_errors = 0;

static void bsd_run(void *) {
  bsd_count = 0;
  bsd_errors = 0;
  while (bsd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bsd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bsd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bsd_start(const String &q) {
  if (bsd_running)
    return false;
  bsd_running = true;
  xTaskCreate(bsd_run, "ble_sniffer_data", 4096, nullptr, 5, &bsd_task);
  return true;
}

static void bsd_stop() {
  bsd_running = false;
}

static void bsd_routes() {
  extern WebServer server;
  server.on("/api/ble sniffer data/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble sniffer data", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble sniffer data/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble sniffer data");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble sniffer data/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bsd_running ? 1 : 0) + ",\"count\":" + String(bsd_count) +
                    ",\"errors\":" + String(bsd_errors) + "}");
  });
}
