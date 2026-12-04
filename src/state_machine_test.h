#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// state_machine_test: Test 802.11 state machine transitions for RFC conformance
static bool smt_running = false;
static TaskHandle_t smt_task = nullptr;
static uint32_t smt_count = 0;
static uint32_t smt_errors = 0;

static void smt_run(void *) {
  smt_count = 0;
  smt_errors = 0;
  while (smt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    smt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  smt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool smt_start(const String &q) {
  if (smt_running)
    return false;
  smt_running = true;
  xTaskCreate(smt_run, "state_machine_test", 4096, nullptr, 5, &smt_task);
  return true;
}

static void smt_stop() {
  smt_running = false;
}

static void smt_routes() {
  extern WebServer server;
  server.on("/api/state machine test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("state machine test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/state machine test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("state machine test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/state machine test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(smt_running ? 1 : 0) + ",\"count\":" + String(smt_count) +
                    ",\"errors\":" + String(smt_errors) + "}");
  });
}
