#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dragonblood_attack: Dragonblood timing/side-channel attack on WPA3 SAE
static bool da_running = false;
static TaskHandle_t da_task = nullptr;
static uint32_t da_count = 0;
static uint32_t da_errors = 0;

static void da_run(void *) {
  da_count = 0;
  da_errors = 0;
  while (da_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    da_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  da_task = nullptr;
  vTaskDelete(nullptr);
}

static bool da_start(const String &q) {
  if (da_running)
    return false;
  da_running = true;
  xTaskCreate(da_run, "dragonblood_attack", 4096, nullptr, 5, &da_task);
  return true;
}

static void da_stop() {
  da_running = false;
}

static void da_routes() {
  extern WebServer server;
  server.on("/api/dragonblood attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dragonblood attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dragonblood attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dragonblood attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dragonblood attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(da_running ? 1 : 0) + ",\"count\":" + String(da_count) +
                    ",\"errors\":" + String(da_errors) + "}");
  });
}
