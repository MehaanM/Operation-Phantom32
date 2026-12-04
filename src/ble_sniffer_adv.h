#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_sniffer_adv: Dedicated BLE advertisement-only sniffer
static bool bsa_running = false;
static TaskHandle_t bsa_task = nullptr;
static uint32_t bsa_count = 0;
static uint32_t bsa_errors = 0;

static void bsa_run(void *) {
  bsa_count = 0;
  bsa_errors = 0;
  while (bsa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bsa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bsa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bsa_start(const String &q) {
  if (bsa_running)
    return false;
  bsa_running = true;
  xTaskCreate(bsa_run, "ble_sniffer_adv", 4096, nullptr, 5, &bsa_task);
  return true;
}

static void bsa_stop() {
  bsa_running = false;
}

static void bsa_routes() {
  extern WebServer server;
  server.on("/api/ble sniffer adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble sniffer adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble sniffer adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble sniffer adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble sniffer adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bsa_running ? 1 : 0) + ",\"count\":" + String(bsa_count) +
                    ",\"errors\":" + String(bsa_errors) + "}");
  });
}
