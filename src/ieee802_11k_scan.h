#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_11k_scan: Scan for 802.11k Radio Resource Management support
static bool i1s1_running = false;
static TaskHandle_t i1s1_task = nullptr;
static uint32_t i1s1_count = 0;
static uint32_t i1s1_errors = 0;

static void i1s1_run(void *) {
  i1s1_count = 0;
  i1s1_errors = 0;
  while (i1s1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    i1s1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  i1s1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool i1s1_start(const String &q) {
  if (i1s1_running)
    return false;
  i1s1_running = true;
  xTaskCreate(i1s1_run, "ieee802_11k_scan", 4096, nullptr, 5, &i1s1_task);
  return true;
}

static void i1s1_stop() {
  i1s1_running = false;
}

static void i1s1_routes() {
  extern WebServer server;
  server.on("/api/ieee802 11k scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 11k scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 11k scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 11k scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 11k scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(i1s1_running ? 1 : 0) + ",\"count\":" +
                    String(i1s1_count) + ",\"errors\":" + String(i1s1_errors) + "}");
  });
}
