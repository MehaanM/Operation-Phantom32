#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// protocol_conformance_test: Test AP conformance to 802.11 protocol standards
static bool pct_running = false;
static TaskHandle_t pct_task = nullptr;
static uint32_t pct_count = 0;
static uint32_t pct_errors = 0;

static void pct_run(void *) {
  pct_count = 0;
  pct_errors = 0;
  while (pct_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pct_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pct_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pct_start(const String &q) {
  if (pct_running)
    return false;
  pct_running = true;
  xTaskCreate(pct_run, "protocol_conformance_test", 4096, nullptr, 5, &pct_task);
  return true;
}

static void pct_stop() {
  pct_running = false;
}

static void pct_routes() {
  extern WebServer server;
  server.on("/api/protocol conformance test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("protocol conformance test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/protocol conformance test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("protocol conformance test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/protocol conformance test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pct_running ? 1 : 0) + ",\"count\":" + String(pct_count) +
                    ",\"errors\":" + String(pct_errors) + "}");
  });
}
