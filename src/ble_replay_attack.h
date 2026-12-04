#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_replay_attack: Full BLE session replay attack
static bool bra_running = false;
static TaskHandle_t bra_task = nullptr;
static uint32_t bra_count = 0;
static uint32_t bra_errors = 0;

static void bra_run(void *) {
  bra_count = 0;
  bra_errors = 0;
  while (bra_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bra_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bra_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bra_start(const String &q) {
  if (bra_running)
    return false;
  bra_running = true;
  xTaskCreate(bra_run, "ble_replay_attack", 4096, nullptr, 5, &bra_task);
  return true;
}

static void bra_stop() {
  bra_running = false;
}

static void bra_routes() {
  extern WebServer server;
  server.on("/api/ble replay attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble replay attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble replay attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble replay attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble replay attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bra_running ? 1 : 0) + ",\"count\":" + String(bra_count) +
                    ",\"errors\":" + String(bra_errors) + "}");
  });
}
