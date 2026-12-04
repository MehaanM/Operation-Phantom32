#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// chain_deauth_evil_twin: Chained deauth + evil twin attack sequence
static bool cdet_running = false;
static TaskHandle_t cdet_task = nullptr;
static uint32_t cdet_count = 0;
static uint32_t cdet_errors = 0;

static void cdet_run(void *) {
  cdet_count = 0;
  cdet_errors = 0;
  while (cdet_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cdet_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cdet_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cdet_start(const String &q) {
  if (cdet_running)
    return false;
  cdet_running = true;
  xTaskCreate(cdet_run, "chain_deauth_evil_twin", 4096, nullptr, 5, &cdet_task);
  return true;
}

static void cdet_stop() {
  cdet_running = false;
}

static void cdet_routes() {
  extern WebServer server;
  server.on("/api/chain deauth evil twin/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("chain deauth evil twin", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/chain deauth evil twin/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("chain deauth evil twin");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/chain deauth evil twin/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cdet_running ? 1 : 0) + ",\"count\":" +
                    String(cdet_count) + ",\"errors\":" + String(cdet_errors) + "}");
  });
}
