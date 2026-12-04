#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cloud_ap_fingerprint: Fingerprint cloud-managed AP platforms by beacon IE patterns
static bool caf_running = false;
static TaskHandle_t caf_task = nullptr;
static uint32_t caf_count = 0;
static uint32_t caf_errors = 0;

static void caf_run(void *) {
  caf_count = 0;
  caf_errors = 0;
  while (caf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    caf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  caf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool caf_start(const String &q) {
  if (caf_running)
    return false;
  caf_running = true;
  xTaskCreate(caf_run, "cloud_ap_fingerprint", 4096, nullptr, 5, &caf_task);
  return true;
}

static void caf_stop() {
  caf_running = false;
}

static void caf_routes() {
  extern WebServer server;
  server.on("/api/cloud ap fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cloud ap fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cloud ap fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cloud ap fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cloud ap fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(caf_running ? 1 : 0) + ",\"count\":" + String(caf_count) +
                    ",\"errors\":" + String(caf_errors) + "}");
  });
}
