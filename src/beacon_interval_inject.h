#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_interval_inject: Inject beacons at non-standard intervals to cause drift
static bool bii_running = false;
static TaskHandle_t bii_task = nullptr;
static uint32_t bii_count = 0;
static uint32_t bii_errors = 0;

static void bii_run(void *) {
  bii_count = 0;
  bii_errors = 0;
  while (bii_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bii_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bii_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bii_start(const String &q) {
  if (bii_running)
    return false;
  bii_running = true;
  xTaskCreate(bii_run, "beacon_interval_inject", 4096, nullptr, 5, &bii_task);
  return true;
}

static void bii_stop() {
  bii_running = false;
}

static void bii_routes() {
  extern WebServer server;
  server.on("/api/beacon interval inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon interval inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon interval inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon interval inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon interval inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bii_running ? 1 : 0) + ",\"count\":" + String(bii_count) +
                    ",\"errors\":" + String(bii_errors) + "}");
  });
}
