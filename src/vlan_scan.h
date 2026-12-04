#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vlan_scan: Scan for IEEE 802.1Q VLAN tags on the network
static bool c3_008_running = false;
static TaskHandle_t c3_008_task = nullptr;
static uint32_t c3_008_count = 0;
static uint32_t c3_008_errors = 0;

static void c3_008_run(void *) {
  c3_008_count = 0;
  c3_008_errors = 0;
  while (c3_008_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_008_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_008_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_008_start(const String &q) {
  if (c3_008_running)
    return false;
  c3_008_running = true;
  xTaskCreate(c3_008_run, "vlan_scan", 4096, nullptr, 5, &c3_008_task);
  return true;
}

static void c3_008_stop() {
  c3_008_running = false;
}

static void c3_008_routes() {
  extern WebServer server;
  server.on("/api/vlan scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vlan scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vlan scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vlan scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_008_running ? 1 : 0) + ",\"count\":" +
                    String(c3_008_count) + ",\"errors\":" + String(c3_008_errors) + "}");
  });
}
