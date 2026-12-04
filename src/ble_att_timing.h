#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_att_timing: Measure ATT response timing for GATT server fingerprinting
static bool bat1_running = false;
static TaskHandle_t bat1_task = nullptr;
static uint32_t bat1_count = 0;
static uint32_t bat1_errors = 0;

static void bat1_run(void *) {
  bat1_count = 0;
  bat1_errors = 0;
  while (bat1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bat1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bat1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bat1_start(const String &q) {
  if (bat1_running)
    return false;
  bat1_running = true;
  xTaskCreate(bat1_run, "ble_att_timing", 4096, nullptr, 5, &bat1_task);
  return true;
}

static void bat1_stop() {
  bat1_running = false;
}

static void bat1_routes() {
  extern WebServer server;
  server.on("/api/ble att timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble att timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble att timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble att timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble att timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bat1_running ? 1 : 0) + ",\"count\":" +
                    String(bat1_count) + ",\"errors\":" + String(bat1_errors) + "}");
  });
}
