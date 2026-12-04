#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// credential_extractor: Extract credentials from captured unencrypted traffic
static bool ce_running = false;
static TaskHandle_t ce_task = nullptr;
static uint32_t ce_count = 0;
static uint32_t ce_errors = 0;

static void ce_run(void *) {
  ce_count = 0;
  ce_errors = 0;
  while (ce_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ce_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ce_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ce_start(const String &q) {
  if (ce_running)
    return false;
  ce_running = true;
  xTaskCreate(ce_run, "credential_extractor", 4096, nullptr, 5, &ce_task);
  return true;
}

static void ce_stop() {
  ce_running = false;
}

static void ce_routes() {
  extern WebServer server;
  server.on("/api/credential extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("credential extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/credential extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("credential extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/credential extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ce_running ? 1 : 0) + ",\"count\":" + String(ce_count) +
                    ",\"errors\":" + String(ce_errors) + "}");
  });
}
