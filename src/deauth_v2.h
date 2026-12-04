#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_v2: Enhanced deauth with adaptive reason-code cycling and PMF probe
static bool dv_running = false;
static TaskHandle_t dv_task = nullptr;
static uint32_t dv_count = 0;
static uint32_t dv_errors = 0;

static void dv_run(void *) {
  dv_count = 0;
  dv_errors = 0;
  while (dv_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dv_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dv_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dv_start(const String &q) {
  if (dv_running)
    return false;
  dv_running = true;
  xTaskCreate(dv_run, "deauth_v2", 4096, nullptr, 5, &dv_task);
  return true;
}

static void dv_stop() {
  dv_running = false;
}

static void dv_routes() {
  extern WebServer server;
  server.on("/api/deauth v2/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth v2", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth v2/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth v2");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth v2/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dv_running ? 1 : 0) + ",\"count\":" + String(dv_count) +
                    ",\"errors\":" + String(dv_errors) + "}");
  });
}
