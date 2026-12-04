#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ipv6_prefix_inject: Inject IPv6 prefix information to redirect traffic
static bool c3_037_running = false;
static TaskHandle_t c3_037_task = nullptr;
static uint32_t c3_037_count = 0;
static uint32_t c3_037_errors = 0;

static void c3_037_run(void *) {
  c3_037_count = 0;
  c3_037_errors = 0;
  while (c3_037_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_037_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_037_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_037_start(const String &q) {
  if (c3_037_running)
    return false;
  c3_037_running = true;
  xTaskCreate(c3_037_run, "ipv6_prefix_inject", 4096, nullptr, 5, &c3_037_task);
  return true;
}

static void c3_037_stop() {
  c3_037_running = false;
}

static void c3_037_routes() {
  extern WebServer server;
  server.on("/api/ipv6 prefix inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ipv6 prefix inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ipv6 prefix inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ipv6 prefix inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ipv6 prefix inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_037_running ? 1 : 0) + ",\"count\":" +
                    String(c3_037_count) + ",\"errors\":" + String(c3_037_errors) + "}");
  });
}
