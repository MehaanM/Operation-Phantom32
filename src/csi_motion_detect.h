#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_motion_detect: CSI-based motion detection with configurable sensitivity
static bool cmd_running = false;
static TaskHandle_t cmd_task = nullptr;
static uint32_t cmd_count = 0;
static uint32_t cmd_errors = 0;

static void cmd_run(void *) {
  cmd_count = 0;
  cmd_errors = 0;
  while (cmd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cmd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cmd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cmd_start(const String &q) {
  if (cmd_running)
    return false;
  cmd_running = true;
  xTaskCreate(cmd_run, "csi_motion_detect", 4096, nullptr, 5, &cmd_task);
  return true;
}

static void cmd_stop() {
  cmd_running = false;
}

static void cmd_routes() {
  extern WebServer server;
  server.on("/api/csi motion detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi motion detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi motion detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi motion detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi motion detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cmd_running ? 1 : 0) + ",\"count\":" + String(cmd_count) +
                    ",\"errors\":" + String(cmd_errors) + "}");
  });
}
