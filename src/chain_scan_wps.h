#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// chain_scan_wps: Chained scan + WPS brute-force attack sequence
static bool csw_running = false;
static TaskHandle_t csw_task = nullptr;
static uint32_t csw_count = 0;
static uint32_t csw_errors = 0;

static void csw_run(void *) {
  csw_count = 0;
  csw_errors = 0;
  while (csw_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    csw_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  csw_task = nullptr;
  vTaskDelete(nullptr);
}

static bool csw_start(const String &q) {
  if (csw_running)
    return false;
  csw_running = true;
  xTaskCreate(csw_run, "chain_scan_wps", 4096, nullptr, 5, &csw_task);
  return true;
}

static void csw_stop() {
  csw_running = false;
}

static void csw_routes() {
  extern WebServer server;
  server.on("/api/chain scan wps/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("chain scan wps", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/chain scan wps/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("chain scan wps");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/chain scan wps/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(csw_running ? 1 : 0) + ",\"count\":" + String(csw_count) +
                    ",\"errors\":" + String(csw_errors) + "}");
  });
}
