#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// icmpv6_ra_inject: Inject ICMPv6 Router Advertisement frames
static bool c3_033_running = false;
static TaskHandle_t c3_033_task = nullptr;
static uint32_t c3_033_count = 0;
static uint32_t c3_033_errors = 0;

static void c3_033_run(void *) {
  c3_033_count = 0;
  c3_033_errors = 0;
  while (c3_033_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_033_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_033_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_033_start(const String &q) {
  if (c3_033_running)
    return false;
  c3_033_running = true;
  xTaskCreate(c3_033_run, "icmpv6_ra_inject", 4096, nullptr, 5, &c3_033_task);
  return true;
}

static void c3_033_stop() {
  c3_033_running = false;
}

static void c3_033_routes() {
  extern WebServer server;
  server.on("/api/icmpv6 ra inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("icmpv6 ra inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/icmpv6 ra inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("icmpv6 ra inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/icmpv6 ra inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_033_running ? 1 : 0) + ",\"count\":" +
                    String(c3_033_count) + ",\"errors\":" + String(c3_033_errors) + "}");
  });
}
