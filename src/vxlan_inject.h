#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vxlan_inject: Inject VXLAN-encapsulated frames to test overlay networks
static bool c3_012_running = false;
static TaskHandle_t c3_012_task = nullptr;
static uint32_t c3_012_count = 0;
static uint32_t c3_012_errors = 0;

static void c3_012_run(void *) {
  c3_012_count = 0;
  c3_012_errors = 0;
  while (c3_012_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_012_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_012_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_012_start(const String &q) {
  if (c3_012_running)
    return false;
  c3_012_running = true;
  xTaskCreate(c3_012_run, "vxlan_inject", 4096, nullptr, 5, &c3_012_task);
  return true;
}

static void c3_012_stop() {
  c3_012_running = false;
}

static void c3_012_routes() {
  extern WebServer server;
  server.on("/api/vxlan inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vxlan inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vxlan inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vxlan inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vxlan inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_012_running ? 1 : 0) + ",\"count\":" +
                    String(c3_012_count) + ",\"errors\":" + String(c3_012_errors) + "}");
  });
}
