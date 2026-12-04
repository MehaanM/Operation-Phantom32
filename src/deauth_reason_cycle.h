#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_reason_cycle: Cycle through all 802.11 reason codes to maximize disconnect rate
static bool drc_running = false;
static TaskHandle_t drc_task = nullptr;
static uint32_t drc_count = 0;
static uint32_t drc_errors = 0;

static void drc_run(void *) {
  drc_count = 0;
  drc_errors = 0;
  while (drc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    drc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  drc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool drc_start(const String &q) {
  if (drc_running)
    return false;
  drc_running = true;
  xTaskCreate(drc_run, "deauth_reason_cycle", 4096, nullptr, 5, &drc_task);
  return true;
}

static void drc_stop() {
  drc_running = false;
}

static void drc_routes() {
  extern WebServer server;
  server.on("/api/deauth reason cycle/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth reason cycle", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth reason cycle/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth reason cycle");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth reason cycle/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(drc_running ? 1 : 0) + ",\"count\":" + String(drc_count) +
                    ",\"errors\":" + String(drc_errors) + "}");
  });
}
