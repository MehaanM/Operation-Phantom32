#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// stp_bpdu_flood: Flood with STP BPDUs to overload switch state machines
static bool c3_015_running = false;
static TaskHandle_t c3_015_task = nullptr;
static uint32_t c3_015_count = 0;
static uint32_t c3_015_errors = 0;

static void c3_015_run(void *) {
  c3_015_count = 0;
  c3_015_errors = 0;
  while (c3_015_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_015_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_015_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_015_start(const String &q) {
  if (c3_015_running)
    return false;
  c3_015_running = true;
  xTaskCreate(c3_015_run, "stp_bpdu_flood", 4096, nullptr, 5, &c3_015_task);
  return true;
}

static void c3_015_stop() {
  c3_015_running = false;
}

static void c3_015_routes() {
  extern WebServer server;
  server.on("/api/stp bpdu flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("stp bpdu flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/stp bpdu flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("stp bpdu flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/stp bpdu flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_015_running ? 1 : 0) + ",\"count\":" +
                    String(c3_015_count) + ",\"errors\":" + String(c3_015_errors) + "}");
  });
}
