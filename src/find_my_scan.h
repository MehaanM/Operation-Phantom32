#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// find_my_scan: Scan for Apple Find My network participant advertisements
static bool fms_running = false;
static TaskHandle_t fms_task = nullptr;
static uint32_t fms_count = 0;
static uint32_t fms_errors = 0;

static void fms_run(void *) {
  fms_count = 0;
  fms_errors = 0;
  while (fms_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fms_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fms_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fms_start(const String &q) {
  if (fms_running)
    return false;
  fms_running = true;
  xTaskCreate(fms_run, "find_my_scan", 4096, nullptr, 5, &fms_task);
  return true;
}

static void fms_stop() {
  fms_running = false;
}

static void fms_routes() {
  extern WebServer server;
  server.on("/api/find my scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("find my scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/find my scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("find my scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/find my scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fms_running ? 1 : 0) + ",\"count\":" + String(fms_count) +
                    ",\"errors\":" + String(fms_errors) + "}");
  });
}
