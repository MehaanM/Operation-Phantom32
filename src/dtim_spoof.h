#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dtim_spoof: Spoof DTIM count in beacon frames
static bool ds8_running = false;
static TaskHandle_t ds8_task = nullptr;
static uint32_t ds8_count = 0;
static uint32_t ds8_errors = 0;

static void ds8_run(void *) {
  ds8_count = 0;
  ds8_errors = 0;
  while (ds8_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds8_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds8_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds8_start(const String &q) {
  if (ds8_running)
    return false;
  ds8_running = true;
  xTaskCreate(ds8_run, "dtim_spoof", 4096, nullptr, 5, &ds8_task);
  return true;
}

static void ds8_stop() {
  ds8_running = false;
}

static void ds8_routes() {
  extern WebServer server;
  server.on("/api/dtim spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dtim spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dtim spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dtim spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dtim spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds8_running ? 1 : 0) + ",\"count\":" + String(ds8_count) +
                    ",\"errors\":" + String(ds8_errors) + "}");
  });
}
