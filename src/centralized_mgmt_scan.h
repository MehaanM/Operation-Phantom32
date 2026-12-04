#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// centralized_mgmt_scan: Enumerate centralized WLAN management platforms
static bool cms_running = false;
static TaskHandle_t cms_task = nullptr;
static uint32_t cms_count = 0;
static uint32_t cms_errors = 0;

static void cms_run(void *) {
  cms_count = 0;
  cms_errors = 0;
  while (cms_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cms_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cms_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cms_start(const String &q) {
  if (cms_running)
    return false;
  cms_running = true;
  xTaskCreate(cms_run, "centralized_mgmt_scan", 4096, nullptr, 5, &cms_task);
  return true;
}

static void cms_stop() {
  cms_running = false;
}

static void cms_routes() {
  extern WebServer server;
  server.on("/api/centralized mgmt scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("centralized mgmt scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/centralized mgmt scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("centralized mgmt scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/centralized mgmt scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cms_running ? 1 : 0) + ",\"count\":" + String(cms_count) +
                    ",\"errors\":" + String(cms_errors) + "}");
  });
}
