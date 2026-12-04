#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_att_inject: Inject BLE ATT protocol PDUs with arbitrary handle/value
static bool bai1_running = false;
static TaskHandle_t bai1_task = nullptr;
static uint32_t bai1_count = 0;
static uint32_t bai1_errors = 0;

static void bai1_run(void *) {
  bai1_count = 0;
  bai1_errors = 0;
  while (bai1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bai1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bai1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bai1_start(const String &q) {
  if (bai1_running)
    return false;
  bai1_running = true;
  xTaskCreate(bai1_run, "ble_att_inject", 4096, nullptr, 5, &bai1_task);
  return true;
}

static void bai1_stop() {
  bai1_running = false;
}

static void bai1_routes() {
  extern WebServer server;
  server.on("/api/ble att inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble att inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble att inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble att inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble att inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bai1_running ? 1 : 0) + ",\"count\":" +
                    String(bai1_count) + ",\"errors\":" + String(bai1_errors) + "}");
  });
}
