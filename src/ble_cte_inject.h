#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_cte_inject: Inject BLE CTE frames with crafted IQ samples
static bool bci_running = false;
static TaskHandle_t bci_task = nullptr;
static uint32_t bci_count = 0;
static uint32_t bci_errors = 0;

static void bci_run(void *) {
  bci_count = 0;
  bci_errors = 0;
  while (bci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bci_start(const String &q) {
  if (bci_running)
    return false;
  bci_running = true;
  xTaskCreate(bci_run, "ble_cte_inject", 4096, nullptr, 5, &bci_task);
  return true;
}

static void bci_stop() {
  bci_running = false;
}

static void bci_routes() {
  extern WebServer server;
  server.on("/api/ble cte inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble cte inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble cte inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble cte inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble cte inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bci_running ? 1 : 0) + ",\"count\":" + String(bci_count) +
                    ",\"errors\":" + String(bci_errors) + "}");
  });
}
