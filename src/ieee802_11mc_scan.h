#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_11mc_scan: Scan for 802.11mc Fine Timing Measurement responders
static bool i1s5_running = false;
static TaskHandle_t i1s5_task = nullptr;
static uint32_t i1s5_count = 0;
static uint32_t i1s5_errors = 0;

static void i1s5_run(void *) {
  i1s5_count = 0;
  i1s5_errors = 0;
  while (i1s5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    i1s5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  i1s5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool i1s5_start(const String &q) {
  if (i1s5_running)
    return false;
  i1s5_running = true;
  xTaskCreate(i1s5_run, "ieee802_11mc_scan", 4096, nullptr, 5, &i1s5_task);
  return true;
}

static void i1s5_stop() {
  i1s5_running = false;
}

static void i1s5_routes() {
  extern WebServer server;
  server.on("/api/ieee802 11mc scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 11mc scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 11mc scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 11mc scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 11mc scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(i1s5_running ? 1 : 0) + ",\"count\":" +
                    String(i1s5_count) + ",\"errors\":" + String(i1s5_errors) + "}");
  });
}
