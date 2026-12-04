#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_ll_inject: Inject BLE Link Layer PDUs at the LL level
static bool bli_running = false;
static TaskHandle_t bli_task = nullptr;
static uint32_t bli_count = 0;
static uint32_t bli_errors = 0;

static void bli_run(void *) {
  bli_count = 0;
  bli_errors = 0;
  while (bli_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bli_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bli_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bli_start(const String &q) {
  if (bli_running)
    return false;
  bli_running = true;
  xTaskCreate(bli_run, "ble_ll_inject", 4096, nullptr, 5, &bli_task);
  return true;
}

static void bli_stop() {
  bli_running = false;
}

static void bli_routes() {
  extern WebServer server;
  server.on("/api/ble ll inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble ll inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble ll inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble ll inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble ll inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bli_running ? 1 : 0) + ",\"count\":" + String(bli_count) +
                    ",\"errors\":" + String(bli_errors) + "}");
  });
}
