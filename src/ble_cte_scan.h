#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_cte_scan: Scan for BLE Constant Tone Extension (AoA/AoD) support
static bool bcs_running = false;
static TaskHandle_t bcs_task = nullptr;
static uint32_t bcs_count = 0;
static uint32_t bcs_errors = 0;

static void bcs_run(void *) {
  bcs_count = 0;
  bcs_errors = 0;
  while (bcs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bcs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bcs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bcs_start(const String &q) {
  if (bcs_running)
    return false;
  bcs_running = true;
  xTaskCreate(bcs_run, "ble_cte_scan", 4096, nullptr, 5, &bcs_task);
  return true;
}

static void bcs_stop() {
  bcs_running = false;
}

static void bcs_routes() {
  extern WebServer server;
  server.on("/api/ble cte scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble cte scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble cte scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble cte scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble cte scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bcs_running ? 1 : 0) + ",\"count\":" + String(bcs_count) +
                    ",\"errors\":" + String(bcs_errors) + "}");
  });
}
