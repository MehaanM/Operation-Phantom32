#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// icmpv6_flood: Flood with ICMPv6 messages to exhaust neighbor tables
static bool c3_034_running = false;
static TaskHandle_t c3_034_task = nullptr;
static uint32_t c3_034_count = 0;
static uint32_t c3_034_errors = 0;

static void c3_034_run(void *) {
  c3_034_count = 0;
  c3_034_errors = 0;
  while (c3_034_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_034_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_034_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_034_start(const String &q) {
  if (c3_034_running)
    return false;
  c3_034_running = true;
  xTaskCreate(c3_034_run, "icmpv6_flood", 4096, nullptr, 5, &c3_034_task);
  return true;
}

static void c3_034_stop() {
  c3_034_running = false;
}

static void c3_034_routes() {
  extern WebServer server;
  server.on("/api/icmpv6 flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("icmpv6 flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/icmpv6 flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("icmpv6 flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/icmpv6 flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_034_running ? 1 : 0) + ",\"count\":" +
                    String(c3_034_count) + ",\"errors\":" + String(c3_034_errors) + "}");
  });
}
