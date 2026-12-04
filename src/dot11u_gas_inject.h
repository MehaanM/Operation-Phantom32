#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11u_gas_inject: Inject 802.11u GAS initial request frames
static bool dgi_running = false;
static TaskHandle_t dgi_task = nullptr;
static uint32_t dgi_count = 0;
static uint32_t dgi_errors = 0;

static void dgi_run(void *) {
  dgi_count = 0;
  dgi_errors = 0;
  while (dgi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dgi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dgi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dgi_start(const String &q) {
  if (dgi_running)
    return false;
  dgi_running = true;
  xTaskCreate(dgi_run, "dot11u_gas_inject", 4096, nullptr, 5, &dgi_task);
  return true;
}

static void dgi_stop() {
  dgi_running = false;
}

static void dgi_routes() {
  extern WebServer server;
  server.on("/api/dot11u gas inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11u gas inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11u gas inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11u gas inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11u gas inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dgi_running ? 1 : 0) + ",\"count\":" + String(dgi_count) +
                    ",\"errors\":" + String(dgi_errors) + "}");
  });
}
