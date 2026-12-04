#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vrrp_inject: Inject VRRP advertisement frames to spoof virtual router
static bool c3_042_running = false;
static TaskHandle_t c3_042_task = nullptr;
static uint32_t c3_042_count = 0;
static uint32_t c3_042_errors = 0;

static void c3_042_run(void *) {
  c3_042_count = 0;
  c3_042_errors = 0;
  while (c3_042_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_042_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_042_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_042_start(const String &q) {
  if (c3_042_running)
    return false;
  c3_042_running = true;
  xTaskCreate(c3_042_run, "vrrp_inject", 4096, nullptr, 5, &c3_042_task);
  return true;
}

static void c3_042_stop() {
  c3_042_running = false;
}

static void c3_042_routes() {
  extern WebServer server;
  server.on("/api/vrrp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vrrp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vrrp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vrrp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vrrp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_042_running ? 1 : 0) + ",\"count\":" +
                    String(c3_042_count) + ",\"errors\":" + String(c3_042_errors) + "}");
  });
}
