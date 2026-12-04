#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pvst_inject: Inject PVST+ frames to trigger per-VLAN STP changes
static bool c3_022_running = false;
static TaskHandle_t c3_022_task = nullptr;
static uint32_t c3_022_count = 0;
static uint32_t c3_022_errors = 0;

static void c3_022_run(void *) {
  c3_022_count = 0;
  c3_022_errors = 0;
  while (c3_022_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_022_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_022_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_022_start(const String &q) {
  if (c3_022_running)
    return false;
  c3_022_running = true;
  xTaskCreate(c3_022_run, "pvst_inject", 4096, nullptr, 5, &c3_022_task);
  return true;
}

static void c3_022_stop() {
  c3_022_running = false;
}

static void c3_022_routes() {
  extern WebServer server;
  server.on("/api/pvst inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pvst inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pvst inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pvst inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pvst inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_022_running ? 1 : 0) + ",\"count\":" +
                    String(c3_022_count) + ",\"errors\":" + String(c3_022_errors) + "}");
  });
}
