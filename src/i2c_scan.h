#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// i2c_scan: Scan I2C bus for connected devices and their addresses
static bool is1_running = false;
static TaskHandle_t is1_task = nullptr;
static uint32_t is1_count = 0;
static uint32_t is1_errors = 0;

static void is1_run(void *) {
  is1_count = 0;
  is1_errors = 0;
  while (is1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    is1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  is1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool is1_start(const String &q) {
  if (is1_running)
    return false;
  is1_running = true;
  xTaskCreate(is1_run, "i2c_scan", 4096, nullptr, 5, &is1_task);
  return true;
}

static void is1_stop() {
  is1_running = false;
}

static void is1_routes() {
  extern WebServer server;
  server.on("/api/i2c scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("i2c scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/i2c scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("i2c scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/i2c scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(is1_running ? 1 : 0) + ",\"count\":" + String(is1_count) +
                    ",\"errors\":" + String(is1_errors) + "}");
  });
}
