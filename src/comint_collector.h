#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// comint_collector: Communications intelligence collection from 802.11 traffic
static bool cc_running = false;
static TaskHandle_t cc_task = nullptr;
static uint32_t cc_count = 0;
static uint32_t cc_errors = 0;

static void cc_run(void *) {
  cc_count = 0;
  cc_errors = 0;
  while (cc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cc_start(const String &q) {
  if (cc_running)
    return false;
  cc_running = true;
  xTaskCreate(cc_run, "comint_collector", 4096, nullptr, 5, &cc_task);
  return true;
}

static void cc_stop() {
  cc_running = false;
}

static void cc_routes() {
  extern WebServer server;
  server.on("/api/comint collector/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("comint collector", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/comint collector/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("comint collector");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/comint collector/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cc_running ? 1 : 0) + ",\"count\":" + String(cc_count) +
                    ",\"errors\":" + String(cc_errors) + "}");
  });
}
