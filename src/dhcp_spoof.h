#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dhcp_spoof: Rogue DHCP server spoofing legitimate IP assignments
static bool ds7_running = false;
static TaskHandle_t ds7_task = nullptr;
static uint32_t ds7_count = 0;
static uint32_t ds7_errors = 0;

static void ds7_run(void *) {
  ds7_count = 0;
  ds7_errors = 0;
  while (ds7_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds7_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds7_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds7_start(const String &q) {
  if (ds7_running)
    return false;
  ds7_running = true;
  xTaskCreate(ds7_run, "dhcp_spoof", 4096, nullptr, 5, &ds7_task);
  return true;
}

static void ds7_stop() {
  ds7_running = false;
}

static void ds7_routes() {
  extern WebServer server;
  server.on("/api/dhcp spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dhcp spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dhcp spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dhcp spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dhcp spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds7_running ? 1 : 0) + ",\"count\":" + String(ds7_count) +
                    ",\"errors\":" + String(ds7_errors) + "}");
  });
}
