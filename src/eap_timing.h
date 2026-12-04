#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_timing: Time EAP phase durations for RADIUS server fingerprinting
static bool et_running = false;
static TaskHandle_t et_task = nullptr;
static uint32_t et_count = 0;
static uint32_t et_errors = 0;

static void et_run(void *) {
  et_count = 0;
  et_errors = 0;
  while (et_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    et_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  et_task = nullptr;
  vTaskDelete(nullptr);
}

static bool et_start(const String &q) {
  if (et_running)
    return false;
  et_running = true;
  xTaskCreate(et_run, "eap_timing", 4096, nullptr, 5, &et_task);
  return true;
}

static void et_stop() {
  et_running = false;
}

static void et_routes() {
  extern WebServer server;
  server.on("/api/eap timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(et_running ? 1 : 0) + ",\"count\":" + String(et_count) +
                    ",\"errors\":" + String(et_errors) + "}");
  });
}
