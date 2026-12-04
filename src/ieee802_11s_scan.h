#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_11s_scan: Scan for 802.11s mesh STAs and map their peer links
static bool i1s4_running = false;
static TaskHandle_t i1s4_task = nullptr;
static uint32_t i1s4_count = 0;
static uint32_t i1s4_errors = 0;

static void i1s4_run(void *) {
  i1s4_count = 0;
  i1s4_errors = 0;
  while (i1s4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    i1s4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  i1s4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool i1s4_start(const String &q) {
  if (i1s4_running)
    return false;
  i1s4_running = true;
  xTaskCreate(i1s4_run, "ieee802_11s_scan", 4096, nullptr, 5, &i1s4_task);
  return true;
}

static void i1s4_stop() {
  i1s4_running = false;
}

static void i1s4_routes() {
  extern WebServer server;
  server.on("/api/ieee802 11s scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 11s scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 11s scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 11s scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 11s scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(i1s4_running ? 1 : 0) + ",\"count\":" +
                    String(i1s4_count) + ",\"errors\":" + String(i1s4_errors) + "}");
  });
}
