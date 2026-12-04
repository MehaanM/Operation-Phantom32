#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dhcp_inject: Inject DHCP options to redirect DNS and gateway
static bool di6_running = false;
static TaskHandle_t di6_task = nullptr;
static uint32_t di6_count = 0;
static uint32_t di6_errors = 0;

static void di6_run(void *) {
  di6_count = 0;
  di6_errors = 0;
  while (di6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di6_start(const String &q) {
  if (di6_running)
    return false;
  di6_running = true;
  xTaskCreate(di6_run, "dhcp_inject", 4096, nullptr, 5, &di6_task);
  return true;
}

static void di6_stop() {
  di6_running = false;
}

static void di6_routes() {
  extern WebServer server;
  server.on("/api/dhcp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dhcp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dhcp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dhcp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dhcp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di6_running ? 1 : 0) + ",\"count\":" + String(di6_count) +
                    ",\"errors\":" + String(di6_errors) + "}");
  });
}
