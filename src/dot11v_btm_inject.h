#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11v_btm_inject: Inject 802.11v BSS Transition Management requests
static bool dbi_running = false;
static TaskHandle_t dbi_task = nullptr;
static uint32_t dbi_count = 0;
static uint32_t dbi_errors = 0;

static void dbi_run(void *) {
  dbi_count = 0;
  dbi_errors = 0;
  while (dbi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dbi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dbi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dbi_start(const String &q) {
  if (dbi_running)
    return false;
  dbi_running = true;
  xTaskCreate(dbi_run, "dot11v_btm_inject", 4096, nullptr, 5, &dbi_task);
  return true;
}

static void dbi_stop() {
  dbi_running = false;
}

static void dbi_routes() {
  extern WebServer server;
  server.on("/api/dot11v btm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11v btm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11v btm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11v btm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11v btm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dbi_running ? 1 : 0) + ",\"count\":" + String(dbi_count) +
                    ",\"errors\":" + String(dbi_errors) + "}");
  });
}
