#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_bonding_timing: Measure channel bonding negotiation timing
static bool cbt_running = false;
static TaskHandle_t cbt_task = nullptr;
static uint32_t cbt_count = 0;
static uint32_t cbt_errors = 0;

static void cbt_run(void *) {
  cbt_count = 0;
  cbt_errors = 0;
  while (cbt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cbt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cbt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cbt_start(const String &q) {
  if (cbt_running)
    return false;
  cbt_running = true;
  xTaskCreate(cbt_run, "channel_bonding_timing", 4096, nullptr, 5, &cbt_task);
  return true;
}

static void cbt_stop() {
  cbt_running = false;
}

static void cbt_routes() {
  extern WebServer server;
  server.on("/api/channel bonding timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel bonding timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel bonding timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel bonding timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel bonding timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cbt_running ? 1 : 0) + ",\"count\":" + String(cbt_count) +
                    ",\"errors\":" + String(cbt_errors) + "}");
  });
}
