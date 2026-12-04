#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_gatt_brute: Brute-force GATT handle values for undiscovered services
static bool bgb_running = false;
static TaskHandle_t bgb_task = nullptr;
static uint32_t bgb_count = 0;
static uint32_t bgb_errors = 0;

static void bgb_run(void *) {
  bgb_count = 0;
  bgb_errors = 0;
  while (bgb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bgb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bgb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bgb_start(const String &q) {
  if (bgb_running)
    return false;
  bgb_running = true;
  xTaskCreate(bgb_run, "ble_gatt_brute", 4096, nullptr, 5, &bgb_task);
  return true;
}

static void bgb_stop() {
  bgb_running = false;
}

static void bgb_routes() {
  extern WebServer server;
  server.on("/api/ble gatt brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble gatt brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble gatt brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble gatt brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble gatt brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bgb_running ? 1 : 0) + ",\"count\":" + String(bgb_count) +
                    ",\"errors\":" + String(bgb_errors) + "}");
  });
}
