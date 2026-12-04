#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_ll_flood: Flood BLE Link Layer with connection update requests
static bool blf_running = false;
static TaskHandle_t blf_task = nullptr;
static uint32_t blf_count = 0;
static uint32_t blf_errors = 0;

static void blf_run(void *) {
  blf_count = 0;
  blf_errors = 0;
  while (blf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    blf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  blf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool blf_start(const String &q) {
  if (blf_running)
    return false;
  blf_running = true;
  xTaskCreate(blf_run, "ble_ll_flood", 4096, nullptr, 5, &blf_task);
  return true;
}

static void blf_stop() {
  blf_running = false;
}

static void blf_routes() {
  extern WebServer server;
  server.on("/api/ble ll flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble ll flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble ll flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble ll flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble ll flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(blf_running ? 1 : 0) + ",\"count\":" + String(blf_count) +
                    ",\"errors\":" + String(blf_errors) + "}");
  });
}
