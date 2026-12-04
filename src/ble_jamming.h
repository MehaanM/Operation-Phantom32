#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_jamming: Jam BLE advertisements by occupying all three adv channels
static bool bj_running = false;
static TaskHandle_t bj_task = nullptr;
static uint32_t bj_count = 0;
static uint32_t bj_errors = 0;

static void bj_run(void *) {
  bj_count = 0;
  bj_errors = 0;
  while (bj_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bj_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bj_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bj_start(const String &q) {
  if (bj_running)
    return false;
  bj_running = true;
  xTaskCreate(bj_run, "ble_jamming", 4096, nullptr, 5, &bj_task);
  return true;
}

static void bj_stop() {
  bj_running = false;
}

static void bj_routes() {
  extern WebServer server;
  server.on("/api/ble jamming/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble jamming", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble jamming/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble jamming");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble jamming/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bj_running ? 1 : 0) + ",\"count\":" + String(bj_count) +
                    ",\"errors\":" + String(bj_errors) + "}");
  });
}
