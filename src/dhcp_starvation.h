#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dhcp_starvation: DHCP starvation attack to exhaust available IP addresses
static bool ds6_running = false;
static TaskHandle_t ds6_task = nullptr;
static uint32_t ds6_count = 0;
static uint32_t ds6_errors = 0;

static void ds6_run(void *) {
  ds6_count = 0;
  ds6_errors = 0;
  while (ds6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds6_start(const String &q) {
  if (ds6_running)
    return false;
  ds6_running = true;
  xTaskCreate(ds6_run, "dhcp_starvation", 4096, nullptr, 5, &ds6_task);
  return true;
}

static void ds6_stop() {
  ds6_running = false;
}

static void ds6_routes() {
  extern WebServer server;
  server.on("/api/dhcp starvation/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dhcp starvation", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dhcp starvation/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dhcp starvation");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dhcp starvation/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds6_running ? 1 : 0) + ",\"count\":" + String(ds6_count) +
                    ",\"errors\":" + String(ds6_errors) + "}");
  });
}
