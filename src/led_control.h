#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// led_control: NeoPixel/LED status indicator controller
static bool lc_running = false;
static TaskHandle_t lc_task = nullptr;
static uint32_t lc_count = 0;
static uint32_t lc_errors = 0;

static void lc_run(void *) {
  lc_count = 0;
  lc_errors = 0;
  while (lc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lc_start(const String &q) {
  if (lc_running)
    return false;
  lc_running = true;
  xTaskCreate(lc_run, "led_control", 4096, nullptr, 5, &lc_task);
  return true;
}

static void lc_stop() {
  lc_running = false;
}

static void lc_routes() {
  extern WebServer server;
  server.on("/api/led control/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("led control", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/led control/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("led control");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/led control/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lc_running ? 1 : 0) + ",\"count\":" + String(lc_count) +
                    ",\"errors\":" + String(lc_errors) + "}");
  });
}
