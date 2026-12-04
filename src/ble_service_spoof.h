#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_service_spoof: Spoof BLE service UUIDs to impersonate a known device type
static bool bss_running = false;
static TaskHandle_t bss_task = nullptr;
static uint32_t bss_count = 0;
static uint32_t bss_errors = 0;

static void bss_run(void *) {
  bss_count = 0;
  bss_errors = 0;
  while (bss_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bss_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bss_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bss_start(const String &q) {
  if (bss_running)
    return false;
  bss_running = true;
  xTaskCreate(bss_run, "ble_service_spoof", 4096, nullptr, 5, &bss_task);
  return true;
}

static void bss_stop() {
  bss_running = false;
}

static void bss_routes() {
  extern WebServer server;
  server.on("/api/ble service spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble service spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble service spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble service spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble service spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bss_running ? 1 : 0) + ",\"count\":" + String(bss_count) +
                    ",\"errors\":" + String(bss_errors) + "}");
  });
}
