#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vlan_hop: VLAN hopping using double-tagging attack
static bool vh_running = false;
static TaskHandle_t vh_task = nullptr;
static uint32_t vh_count = 0;
static uint32_t vh_errors = 0;

static void vh_run(void *) {
  vh_count = 0;
  vh_errors = 0;
  while (vh_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    vh_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  vh_task = nullptr;
  vTaskDelete(nullptr);
}

static bool vh_start(const String &q) {
  if (vh_running)
    return false;
  vh_running = true;
  xTaskCreate(vh_run, "vlan_hop", 4096, nullptr, 5, &vh_task);
  return true;
}

static void vh_stop() {
  vh_running = false;
}

static void vh_routes() {
  extern WebServer server;
  server.on("/api/vlan hop/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vlan hop", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vlan hop/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vlan hop");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan hop/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(vh_running ? 1 : 0) + ",\"count\":" + String(vh_count) +
                    ",\"errors\":" + String(vh_errors) + "}");
  });
}
