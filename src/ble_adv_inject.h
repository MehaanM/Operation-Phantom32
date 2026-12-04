#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_adv_inject: Inject arbitrary BLE advertisement frames
static bool bai_running = false;
static TaskHandle_t bai_task = nullptr;
static uint32_t bai_count = 0;
static uint32_t bai_errors = 0;

static void bai_run(void *) {
  bai_count = 0;
  bai_errors = 0;
  while (bai_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bai_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bai_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bai_start(const String &q) {
  if (bai_running)
    return false;
  bai_running = true;
  xTaskCreate(bai_run, "ble_adv_inject", 4096, nullptr, 5, &bai_task);
  return true;
}

static void bai_stop() {
  bai_running = false;
}

static void bai_routes() {
  extern WebServer server;
  server.on("/api/ble adv inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble adv inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble adv inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble adv inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble adv inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bai_running ? 1 : 0) + ",\"count\":" + String(bai_count) +
                    ",\"errors\":" + String(bai_errors) + "}");
  });
}
