#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_conn_timing: Measure BLE connection establishment timing
static bool bct_running = false;
static TaskHandle_t bct_task = nullptr;
static uint32_t bct_count = 0;
static uint32_t bct_errors = 0;

static void bct_run(void *) {
  bct_count = 0;
  bct_errors = 0;
  while (bct_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bct_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bct_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bct_start(const String &q) {
  if (bct_running)
    return false;
  bct_running = true;
  xTaskCreate(bct_run, "ble_conn_timing", 4096, nullptr, 5, &bct_task);
  return true;
}

static void bct_stop() {
  bct_running = false;
}

static void bct_routes() {
  extern WebServer server;
  server.on("/api/ble conn timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble conn timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble conn timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble conn timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble conn timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bct_running ? 1 : 0) + ",\"count\":" + String(bct_count) +
                    ",\"errors\":" + String(bct_errors) + "}");
  });
}
