#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beamforming_capture: Capture and analyze beamforming feedback matrices
static bool bc2_running = false;
static TaskHandle_t bc2_task = nullptr;
static uint32_t bc2_count = 0;
static uint32_t bc2_errors = 0;

static void bc2_run(void *) {
  bc2_count = 0;
  bc2_errors = 0;
  while (bc2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bc2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bc2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bc2_start(const String &q) {
  if (bc2_running)
    return false;
  bc2_running = true;
  xTaskCreate(bc2_run, "beamforming_capture", 4096, nullptr, 5, &bc2_task);
  return true;
}

static void bc2_stop() {
  bc2_running = false;
}

static void bc2_routes() {
  extern WebServer server;
  server.on("/api/beamforming capture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beamforming capture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beamforming capture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beamforming capture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beamforming capture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bc2_running ? 1 : 0) + ",\"count\":" + String(bc2_count) +
                    ",\"errors\":" + String(bc2_errors) + "}");
  });
}
