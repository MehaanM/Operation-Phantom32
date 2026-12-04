#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// knx_group_scan: Enumerate KNX group addresses by monitoring bus traffic
static bool kgs_running = false;
static TaskHandle_t kgs_task = nullptr;
static uint32_t kgs_count = 0;
static uint32_t kgs_errors = 0;

static void kgs_run(void *) {
  kgs_count = 0;
  kgs_errors = 0;
  while (kgs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    kgs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  kgs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool kgs_start(const String &q) {
  if (kgs_running)
    return false;
  kgs_running = true;
  xTaskCreate(kgs_run, "knx_group_scan", 4096, nullptr, 5, &kgs_task);
  return true;
}

static void kgs_stop() {
  kgs_running = false;
}

static void kgs_routes() {
  extern WebServer server;
  server.on("/api/knx group scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("knx group scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/knx group scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("knx group scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/knx group scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(kgs_running ? 1 : 0) + ",\"count\":" + String(kgs_count) +
                    ",\"errors\":" + String(kgs_errors) + "}");
  });
}
