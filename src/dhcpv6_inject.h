#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dhcpv6_inject: Inject DHCPv6 responses to redirect IPv6 clients
static bool c3_032_running = false;
static TaskHandle_t c3_032_task = nullptr;
static uint32_t c3_032_count = 0;
static uint32_t c3_032_errors = 0;

static void c3_032_run(void *) {
  c3_032_count = 0;
  c3_032_errors = 0;
  while (c3_032_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_032_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_032_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_032_start(const String &q) {
  if (c3_032_running)
    return false;
  c3_032_running = true;
  xTaskCreate(c3_032_run, "dhcpv6_inject", 4096, nullptr, 5, &c3_032_task);
  return true;
}

static void c3_032_stop() {
  c3_032_running = false;
}

static void c3_032_routes() {
  extern WebServer server;
  server.on("/api/dhcpv6 inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dhcpv6 inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dhcpv6 inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dhcpv6 inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dhcpv6 inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_032_running ? 1 : 0) + ",\"count\":" +
                    String(c3_032_count) + ",\"errors\":" + String(c3_032_errors) + "}");
  });
}
