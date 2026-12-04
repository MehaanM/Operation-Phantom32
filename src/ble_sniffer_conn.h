#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_sniffer_conn: Dedicated BLE connection-mode sniffer
static bool bsc_running = false;
static TaskHandle_t bsc_task = nullptr;
static uint32_t bsc_count = 0;
static uint32_t bsc_errors = 0;

static void bsc_run(void *) {
  bsc_count = 0;
  bsc_errors = 0;
  while (bsc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bsc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bsc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bsc_start(const String &q) {
  if (bsc_running)
    return false;
  bsc_running = true;
  xTaskCreate(bsc_run, "ble_sniffer_conn", 4096, nullptr, 5, &bsc_task);
  return true;
}

static void bsc_stop() {
  bsc_running = false;
}

static void bsc_routes() {
  extern WebServer server;
  server.on("/api/ble sniffer conn/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble sniffer conn", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble sniffer conn/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble sniffer conn");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble sniffer conn/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bsc_running ? 1 : 0) + ",\"count\":" + String(bsc_count) +
                    ",\"errors\":" + String(bsc_errors) + "}");
  });
}
