#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_bonding_inject: Inject channel bonding IE changes to force 20/40MHz switch
static bool cbi_running = false;
static TaskHandle_t cbi_task = nullptr;
static uint32_t cbi_count = 0;
static uint32_t cbi_errors = 0;

static void cbi_run(void *) {
  cbi_count = 0;
  cbi_errors = 0;
  while (cbi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cbi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cbi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cbi_start(const String &q) {
  if (cbi_running)
    return false;
  cbi_running = true;
  xTaskCreate(cbi_run, "channel_bonding_inject", 4096, nullptr, 5, &cbi_task);
  return true;
}

static void cbi_stop() {
  cbi_running = false;
}

static void cbi_routes() {
  extern WebServer server;
  server.on("/api/channel bonding inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel bonding inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel bonding inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel bonding inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel bonding inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cbi_running ? 1 : 0) + ",\"count\":" + String(cbi_count) +
                    ",\"errors\":" + String(cbi_errors) + "}");
  });
}
