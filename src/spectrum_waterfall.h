#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spectrum_waterfall: Real-time spectrum waterfall display over serial
static bool sw_running = false;
static TaskHandle_t sw_task = nullptr;
static uint32_t sw_count = 0;
static uint32_t sw_errors = 0;

static void sw_run(void *) {
  sw_count = 0;
  sw_errors = 0;
  while (sw_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sw_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sw_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sw_start(const String &q) {
  if (sw_running)
    return false;
  sw_running = true;
  xTaskCreate(sw_run, "spectrum_waterfall", 4096, nullptr, 5, &sw_task);
  return true;
}

static void sw_stop() {
  sw_running = false;
}

static void sw_routes() {
  extern WebServer server;
  server.on("/api/spectrum waterfall/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spectrum waterfall", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spectrum waterfall/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spectrum waterfall");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spectrum waterfall/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sw_running ? 1 : 0) + ",\"count\":" + String(sw_count) +
                    ",\"errors\":" + String(sw_errors) + "}");
  });
}
