#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// baseline_capture: Capture a full network baseline snapshot
static bool bc1_running = false;
static TaskHandle_t bc1_task = nullptr;
static uint32_t bc1_count = 0;
static uint32_t bc1_errors = 0;

static void bc1_run(void *) {
  bc1_count = 0;
  bc1_errors = 0;
  while (bc1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bc1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bc1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bc1_start(const String &q) {
  if (bc1_running)
    return false;
  bc1_running = true;
  xTaskCreate(bc1_run, "baseline_capture", 4096, nullptr, 5, &bc1_task);
  return true;
}

static void bc1_stop() {
  bc1_running = false;
}

static void bc1_routes() {
  extern WebServer server;
  server.on("/api/baseline capture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("baseline capture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/baseline capture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("baseline capture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/baseline capture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bc1_running ? 1 : 0) + ",\"count\":" + String(bc1_count) +
                    ",\"errors\":" + String(bc1_errors) + "}");
  });
}
