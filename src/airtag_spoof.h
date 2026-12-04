#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// airtag_spoof: Spoof Apple AirTag advertisement for location testing
static bool as5_running = false;
static TaskHandle_t as5_task = nullptr;
static uint32_t as5_count = 0;
static uint32_t as5_errors = 0;

static void as5_run(void *) {
  as5_count = 0;
  as5_errors = 0;
  while (as5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as5_start(const String &q) {
  if (as5_running)
    return false;
  as5_running = true;
  xTaskCreate(as5_run, "airtag_spoof", 4096, nullptr, 5, &as5_task);
  return true;
}

static void as5_stop() {
  as5_running = false;
}

static void as5_routes() {
  extern WebServer server;
  server.on("/api/airtag spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("airtag spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/airtag spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("airtag spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/airtag spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as5_running ? 1 : 0) + ",\"count\":" + String(as5_count) +
                    ",\"errors\":" + String(as5_errors) + "}");
  });
}
