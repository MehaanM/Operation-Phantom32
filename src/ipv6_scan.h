#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ipv6_scan: Scan for IPv6-capable nodes on the local network
static bool c3_036_running = false;
static TaskHandle_t c3_036_task = nullptr;
static uint32_t c3_036_count = 0;
static uint32_t c3_036_errors = 0;

static void c3_036_run(void *) {
  c3_036_count = 0;
  c3_036_errors = 0;
  while (c3_036_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_036_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_036_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_036_start(const String &q) {
  if (c3_036_running)
    return false;
  c3_036_running = true;
  xTaskCreate(c3_036_run, "ipv6_scan", 4096, nullptr, 5, &c3_036_task);
  return true;
}

static void c3_036_stop() {
  c3_036_running = false;
}

static void c3_036_routes() {
  extern WebServer server;
  server.on("/api/ipv6 scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ipv6 scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ipv6 scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ipv6 scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ipv6 scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_036_running ? 1 : 0) + ",\"count\":" +
                    String(c3_036_count) + ",\"errors\":" + String(c3_036_errors) + "}");
  });
}
