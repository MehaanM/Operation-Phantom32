#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_interval_spoof: Spoof beacon interval value in IEs
static bool bis1_running = false;
static TaskHandle_t bis1_task = nullptr;
static uint32_t bis1_count = 0;
static uint32_t bis1_errors = 0;

static void bis1_run(void *) {
  bis1_count = 0;
  bis1_errors = 0;
  while (bis1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bis1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bis1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bis1_start(const String &q) {
  if (bis1_running)
    return false;
  bis1_running = true;
  xTaskCreate(bis1_run, "beacon_interval_spoof", 4096, nullptr, 5, &bis1_task);
  return true;
}

static void bis1_stop() {
  bis1_running = false;
}

static void bis1_routes() {
  extern WebServer server;
  server.on("/api/beacon interval spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon interval spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon interval spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon interval spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon interval spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bis1_running ? 1 : 0) + ",\"count\":" +
                    String(bis1_count) + ",\"errors\":" + String(bis1_errors) + "}");
  });
}
