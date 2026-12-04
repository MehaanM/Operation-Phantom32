#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_ll_timing: Analyze LE Link Layer timing for connection parameter inference
static bool blt_running = false;
static TaskHandle_t blt_task = nullptr;
static uint32_t blt_count = 0;
static uint32_t blt_errors = 0;

static void blt_run(void *) {
  blt_count = 0;
  blt_errors = 0;
  while (blt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    blt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  blt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool blt_start(const String &q) {
  if (blt_running)
    return false;
  blt_running = true;
  xTaskCreate(blt_run, "ble_ll_timing", 4096, nullptr, 5, &blt_task);
  return true;
}

static void blt_stop() {
  blt_running = false;
}

static void blt_routes() {
  extern WebServer server;
  server.on("/api/ble ll timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble ll timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble ll timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble ll timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble ll timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(blt_running ? 1 : 0) + ",\"count\":" + String(blt_count) +
                    ",\"errors\":" + String(blt_errors) + "}");
  });
}
