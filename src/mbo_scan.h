#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mbo_scan: Scan for MBO (Multi-Band Operation) support on APs
static bool ms7_running = false;
static TaskHandle_t ms7_task = nullptr;
static uint32_t ms7_count = 0;
static uint32_t ms7_errors = 0;

static void ms7_run(void *) {
  ms7_count = 0;
  ms7_errors = 0;
  while (ms7_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms7_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms7_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms7_start(const String &q) {
  if (ms7_running)
    return false;
  ms7_running = true;
  xTaskCreate(ms7_run, "mbo_scan", 4096, nullptr, 5, &ms7_task);
  return true;
}

static void ms7_stop() {
  ms7_running = false;
}

static void ms7_routes() {
  extern WebServer server;
  server.on("/api/mbo scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mbo scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mbo scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mbo scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mbo scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms7_running ? 1 : 0) + ",\"count\":" + String(ms7_count) +
                    ",\"errors\":" + String(ms7_errors) + "}");
  });
}
