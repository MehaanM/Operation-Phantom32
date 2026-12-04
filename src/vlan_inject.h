#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vlan_inject: Inject 802.1Q VLAN-tagged frames into bridged segments
static bool vi_running = false;
static TaskHandle_t vi_task = nullptr;
static uint32_t vi_count = 0;
static uint32_t vi_errors = 0;

static void vi_run(void *) {
  vi_count = 0;
  vi_errors = 0;
  while (vi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    vi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  vi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool vi_start(const String &q) {
  if (vi_running)
    return false;
  vi_running = true;
  xTaskCreate(vi_run, "vlan_inject", 4096, nullptr, 5, &vi_task);
  return true;
}

static void vi_stop() {
  vi_running = false;
}

static void vi_routes() {
  extern WebServer server;
  server.on("/api/vlan inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vlan inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vlan inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vlan inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(vi_running ? 1 : 0) + ",\"count\":" + String(vi_count) +
                    ",\"errors\":" + String(vi_errors) + "}");
  });
}
