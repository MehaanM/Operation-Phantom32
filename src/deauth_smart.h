#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_smart: Smart deauth targeting highest-traffic clients first
static bool ds_running = false;
static TaskHandle_t ds_task = nullptr;
static uint32_t ds_count = 0;
static uint32_t ds_errors = 0;

static void ds_run(void *) {
  ds_count = 0;
  ds_errors = 0;
  while (ds_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds_start(const String &q) {
  if (ds_running)
    return false;
  ds_running = true;
  xTaskCreate(ds_run, "deauth_smart", 4096, nullptr, 5, &ds_task);
  return true;
}

static void ds_stop() {
  ds_running = false;
}

static void ds_routes() {
  extern WebServer server;
  server.on("/api/deauth smart/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth smart", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth smart/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth smart");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth smart/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds_running ? 1 : 0) + ",\"count\":" + String(ds_count) +
                    ",\"errors\":" + String(ds_errors) + "}");
  });
}
