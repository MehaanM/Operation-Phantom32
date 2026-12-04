#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// power_control: Dynamic CPU power management for battery optimization
static bool pc_running = false;
static TaskHandle_t pc_task = nullptr;
static uint32_t pc_count = 0;
static uint32_t pc_errors = 0;

static void pc_run(void *) {
  pc_count = 0;
  pc_errors = 0;
  while (pc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pc_start(const String &q) {
  if (pc_running)
    return false;
  pc_running = true;
  xTaskCreate(pc_run, "power_control", 4096, nullptr, 5, &pc_task);
  return true;
}

static void pc_stop() {
  pc_running = false;
}

static void pc_routes() {
  extern WebServer server;
  server.on("/api/power control/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("power control", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/power control/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("power control");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/power control/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pc_running ? 1 : 0) + ",\"count\":" + String(pc_count) +
                    ",\"errors\":" + String(pc_errors) + "}");
  });
}
