#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_conn_replay: Replay captured BLE connection setup exchanges
static bool bcr_running = false;
static TaskHandle_t bcr_task = nullptr;
static uint32_t bcr_count = 0;
static uint32_t bcr_errors = 0;

static void bcr_run(void *) {
  bcr_count = 0;
  bcr_errors = 0;
  while (bcr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bcr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bcr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bcr_start(const String &q) {
  if (bcr_running)
    return false;
  bcr_running = true;
  xTaskCreate(bcr_run, "ble_conn_replay", 4096, nullptr, 5, &bcr_task);
  return true;
}

static void bcr_stop() {
  bcr_running = false;
}

static void bcr_routes() {
  extern WebServer server;
  server.on("/api/ble conn replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble conn replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble conn replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble conn replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble conn replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bcr_running ? 1 : 0) + ",\"count\":" + String(bcr_count) +
                    ",\"errors\":" + String(bcr_errors) + "}");
  });
}
