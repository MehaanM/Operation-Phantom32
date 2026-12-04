#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_replay_adv: BLE advertisement replay attack
static bool bra1_running = false;
static TaskHandle_t bra1_task = nullptr;
static uint32_t bra1_count = 0;
static uint32_t bra1_errors = 0;

static void bra1_run(void *) {
  bra1_count = 0;
  bra1_errors = 0;
  while (bra1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bra1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bra1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bra1_start(const String &q) {
  if (bra1_running)
    return false;
  bra1_running = true;
  xTaskCreate(bra1_run, "ble_replay_adv", 4096, nullptr, 5, &bra1_task);
  return true;
}

static void bra1_stop() {
  bra1_running = false;
}

static void bra1_routes() {
  extern WebServer server;
  server.on("/api/ble replay adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble replay adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble replay adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble replay adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble replay adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bra1_running ? 1 : 0) + ",\"count\":" +
                    String(bra1_count) + ",\"errors\":" + String(bra1_errors) + "}");
  });
}
