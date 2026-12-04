#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// air_provisioning_scan: Scan for over-the-air provisioning beacons
static bool aps_running = false;
static TaskHandle_t aps_task = nullptr;
static uint32_t aps_count = 0;
static uint32_t aps_errors = 0;

static void aps_run(void *) {
  aps_count = 0;
  aps_errors = 0;
  while (aps_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    aps_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  aps_task = nullptr;
  vTaskDelete(nullptr);
}

static bool aps_start(const String &q) {
  if (aps_running)
    return false;
  aps_running = true;
  xTaskCreate(aps_run, "air_provisioning_scan", 4096, nullptr, 5, &aps_task);
  return true;
}

static void aps_stop() {
  aps_running = false;
}

static void aps_routes() {
  extern WebServer server;
  server.on("/api/air provisioning scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("air provisioning scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/air provisioning scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("air provisioning scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/air provisioning scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(aps_running ? 1 : 0) + ",\"count\":" + String(aps_count) +
                    ",\"errors\":" + String(aps_errors) + "}");
  });
}
