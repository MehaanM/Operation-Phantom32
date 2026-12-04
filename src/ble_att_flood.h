#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_att_flood: Flood a connected BLE device with ATT requests
static bool baf1_running = false;
static TaskHandle_t baf1_task = nullptr;
static uint32_t baf1_count = 0;
static uint32_t baf1_errors = 0;

static void baf1_run(void *) {
  baf1_count = 0;
  baf1_errors = 0;
  while (baf1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    baf1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  baf1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool baf1_start(const String &q) {
  if (baf1_running)
    return false;
  baf1_running = true;
  xTaskCreate(baf1_run, "ble_att_flood", 4096, nullptr, 5, &baf1_task);
  return true;
}

static void baf1_stop() {
  baf1_running = false;
}

static void baf1_routes() {
  extern WebServer server;
  server.on("/api/ble att flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble att flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble att flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble att flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble att flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(baf1_running ? 1 : 0) + ",\"count\":" +
                    String(baf1_count) + ",\"errors\":" + String(baf1_errors) + "}");
  });
}
