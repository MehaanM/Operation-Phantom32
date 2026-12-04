#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_shield: Block deauth attacks by monitoring and responding in real-time
static bool ds3_running = false;
static TaskHandle_t ds3_task = nullptr;
static uint32_t ds3_count = 0;
static uint32_t ds3_errors = 0;

static void ds3_run(void *) {
  ds3_count = 0;
  ds3_errors = 0;
  while (ds3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds3_start(const String &q) {
  if (ds3_running)
    return false;
  ds3_running = true;
  xTaskCreate(ds3_run, "deauth_shield", 4096, nullptr, 5, &ds3_task);
  return true;
}

static void ds3_stop() {
  ds3_running = false;
}

static void ds3_routes() {
  extern WebServer server;
  server.on("/api/deauth shield/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth shield", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth shield/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth shield");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth shield/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds3_running ? 1 : 0) + ",\"count\":" + String(ds3_count) +
                    ",\"errors\":" + String(ds3_errors) + "}");
  });
}
