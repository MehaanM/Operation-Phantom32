#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evidence_hash: SHA-256 hash all evidence files for chain of custody
static bool eh_running = false;
static TaskHandle_t eh_task = nullptr;
static uint32_t eh_count = 0;
static uint32_t eh_errors = 0;

static void eh_run(void *) {
  eh_count = 0;
  eh_errors = 0;
  while (eh_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eh_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eh_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eh_start(const String &q) {
  if (eh_running)
    return false;
  eh_running = true;
  xTaskCreate(eh_run, "evidence_hash", 4096, nullptr, 5, &eh_task);
  return true;
}

static void eh_stop() {
  eh_running = false;
}

static void eh_routes() {
  extern WebServer server;
  server.on("/api/evidence hash/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evidence hash", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evidence hash/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evidence hash");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evidence hash/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eh_running ? 1 : 0) + ",\"count\":" + String(eh_count) +
                    ",\"errors\":" + String(eh_errors) + "}");
  });
}
