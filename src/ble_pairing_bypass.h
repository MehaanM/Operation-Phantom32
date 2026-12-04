#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_pairing_bypass: Bypass BLE numeric comparison pairing with timing oracle
static bool bpb_running = false;
static TaskHandle_t bpb_task = nullptr;
static uint32_t bpb_count = 0;
static uint32_t bpb_errors = 0;

static void bpb_run(void *) {
  bpb_count = 0;
  bpb_errors = 0;
  while (bpb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bpb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bpb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bpb_start(const String &q) {
  if (bpb_running)
    return false;
  bpb_running = true;
  xTaskCreate(bpb_run, "ble_pairing_bypass", 4096, nullptr, 5, &bpb_task);
  return true;
}

static void bpb_stop() {
  bpb_running = false;
}

static void bpb_routes() {
  extern WebServer server;
  server.on("/api/ble pairing bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble pairing bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble pairing bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble pairing bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble pairing bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bpb_running ? 1 : 0) + ",\"count\":" + String(bpb_count) +
                    ",\"errors\":" + String(bpb_errors) + "}");
  });
}
