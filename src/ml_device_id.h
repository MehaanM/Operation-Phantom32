#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ml_device_id: ML-based device identification from frame patterns
static bool mdi_running = false;
static TaskHandle_t mdi_task = nullptr;
static uint32_t mdi_count = 0;
static uint32_t mdi_errors = 0;

static void mdi_run(void *) {
  mdi_count = 0;
  mdi_errors = 0;
  while (mdi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mdi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mdi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mdi_start(const String &q) {
  if (mdi_running)
    return false;
  mdi_running = true;
  xTaskCreate(mdi_run, "ml_device_id", 4096, nullptr, 5, &mdi_task);
  return true;
}

static void mdi_stop() {
  mdi_running = false;
}

static void mdi_routes() {
  extern WebServer server;
  server.on("/api/ml device id/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ml device id", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ml device id/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ml device id");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ml device id/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mdi_running ? 1 : 0) + ",\"count\":" + String(mdi_count) +
                    ",\"errors\":" + String(mdi_errors) + "}");
  });
}
