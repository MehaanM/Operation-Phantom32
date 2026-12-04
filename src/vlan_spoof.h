#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vlan_spoof: Spoof VLAN assignments via crafted DTP/VTP frames
static bool vs_running = false;
static TaskHandle_t vs_task = nullptr;
static uint32_t vs_count = 0;
static uint32_t vs_errors = 0;

static void vs_run(void *) {
  vs_count = 0;
  vs_errors = 0;
  while (vs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    vs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  vs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool vs_start(const String &q) {
  if (vs_running)
    return false;
  vs_running = true;
  xTaskCreate(vs_run, "vlan_spoof", 4096, nullptr, 5, &vs_task);
  return true;
}

static void vs_stop() {
  vs_running = false;
}

static void vs_routes() {
  extern WebServer server;
  server.on("/api/vlan spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vlan spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vlan spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vlan spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(vs_running ? 1 : 0) + ",\"count\":" + String(vs_count) +
                    ",\"errors\":" + String(vs_errors) + "}");
  });
}
