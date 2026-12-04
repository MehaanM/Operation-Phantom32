#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_adv_replay: Replay a captured BLE advertisement stream
static bool bar_running = false;
static TaskHandle_t bar_task = nullptr;
static uint32_t bar_count = 0;
static uint32_t bar_errors = 0;

static void bar_run(void *) {
  bar_count = 0;
  bar_errors = 0;
  while (bar_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bar_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bar_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bar_start(const String &q) {
  if (bar_running)
    return false;
  bar_running = true;
  xTaskCreate(bar_run, "ble_adv_replay", 4096, nullptr, 5, &bar_task);
  return true;
}

static void bar_stop() {
  bar_running = false;
}

static void bar_routes() {
  extern WebServer server;
  server.on("/api/ble adv replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble adv replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble adv replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble adv replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble adv replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bar_running ? 1 : 0) + ",\"count\":" + String(bar_count) +
                    ",\"errors\":" + String(bar_errors) + "}");
  });
}
