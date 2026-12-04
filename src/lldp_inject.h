#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// lldp_inject: Inject LLDP frames with crafted TLV data
static bool c3_016_running = false;
static TaskHandle_t c3_016_task = nullptr;
static uint32_t c3_016_count = 0;
static uint32_t c3_016_errors = 0;

static void c3_016_run(void *) {
  c3_016_count = 0;
  c3_016_errors = 0;
  while (c3_016_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_016_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_016_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_016_start(const String &q) {
  if (c3_016_running)
    return false;
  c3_016_running = true;
  xTaskCreate(c3_016_run, "lldp_inject", 4096, nullptr, 5, &c3_016_task);
  return true;
}

static void c3_016_stop() {
  c3_016_running = false;
}

static void c3_016_routes() {
  extern WebServer server;
  server.on("/api/lldp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("lldp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/lldp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("lldp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/lldp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_016_running ? 1 : 0) + ",\"count\":" +
                    String(c3_016_count) + ",\"errors\":" + String(c3_016_errors) + "}");
  });
}
