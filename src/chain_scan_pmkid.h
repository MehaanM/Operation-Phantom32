#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// chain_scan_pmkid: Chained scan + PMKID capture attack sequence
static bool csp_running = false;
static TaskHandle_t csp_task = nullptr;
static uint32_t csp_count = 0;
static uint32_t csp_errors = 0;

static void csp_run(void *) {
  csp_count = 0;
  csp_errors = 0;
  while (csp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    csp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  csp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool csp_start(const String &q) {
  if (csp_running)
    return false;
  csp_running = true;
  xTaskCreate(csp_run, "chain_scan_pmkid", 4096, nullptr, 5, &csp_task);
  return true;
}

static void csp_stop() {
  csp_running = false;
}

static void csp_routes() {
  extern WebServer server;
  server.on("/api/chain scan pmkid/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("chain scan pmkid", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/chain scan pmkid/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("chain scan pmkid");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/chain scan pmkid/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(csp_running ? 1 : 0) + ",\"count\":" + String(csp_count) +
                    ",\"errors\":" + String(csp_errors) + "}");
  });
}
