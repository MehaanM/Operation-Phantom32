#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dlms_inject: Inject DLMS/COSEM APDU frames to smart meters
static bool di4_running = false;
static TaskHandle_t di4_task = nullptr;
static uint32_t di4_count = 0;
static uint32_t di4_errors = 0;

static void di4_run(void *) {
  di4_count = 0;
  di4_errors = 0;
  while (di4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di4_start(const String &q) {
  if (di4_running)
    return false;
  di4_running = true;
  xTaskCreate(di4_run, "dlms_inject", 4096, nullptr, 5, &di4_task);
  return true;
}

static void di4_stop() {
  di4_running = false;
}

static void di4_routes() {
  extern WebServer server;
  server.on("/api/dlms inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dlms inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dlms inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dlms inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dlms inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di4_running ? 1 : 0) + ",\"count\":" + String(di4_count) +
                    ",\"errors\":" + String(di4_errors) + "}");
  });
}
