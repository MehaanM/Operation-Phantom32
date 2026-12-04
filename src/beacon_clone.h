#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_clone: Clone a real AP beacon byte-for-byte for a perfect evil twin
static bool bc_running = false;
static TaskHandle_t bc_task = nullptr;
static uint32_t bc_count = 0;
static uint32_t bc_errors = 0;

static void bc_run(void *) {
  bc_count = 0;
  bc_errors = 0;
  while (bc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bc_start(const String &q) {
  if (bc_running)
    return false;
  bc_running = true;
  xTaskCreate(bc_run, "beacon_clone", 4096, nullptr, 5, &bc_task);
  return true;
}

static void bc_stop() {
  bc_running = false;
}

static void bc_routes() {
  extern WebServer server;
  server.on("/api/beacon clone/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon clone", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon clone/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon clone");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon clone/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bc_running ? 1 : 0) + ",\"count\":" + String(bc_count) +
                    ",\"errors\":" + String(bc_errors) + "}");
  });
}
