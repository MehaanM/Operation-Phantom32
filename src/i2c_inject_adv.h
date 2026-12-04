#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// i2c_inject_adv: Advanced I2C injector with register-level control
static bool iia_running = false;
static TaskHandle_t iia_task = nullptr;
static uint32_t iia_count = 0;
static uint32_t iia_errors = 0;

static void iia_run(void *) {
  iia_count = 0;
  iia_errors = 0;
  while (iia_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    iia_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  iia_task = nullptr;
  vTaskDelete(nullptr);
}

static bool iia_start(const String &q) {
  if (iia_running)
    return false;
  iia_running = true;
  xTaskCreate(iia_run, "i2c_inject_adv", 4096, nullptr, 5, &iia_task);
  return true;
}

static void iia_stop() {
  iia_running = false;
}

static void iia_routes() {
  extern WebServer server;
  server.on("/api/i2c inject adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("i2c inject adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/i2c inject adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("i2c inject adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/i2c inject adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(iia_running ? 1 : 0) + ",\"count\":" + String(iia_count) +
                    ",\"errors\":" + String(iia_errors) + "}");
  });
}
