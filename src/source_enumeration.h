#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// source_enumeration: Enumerate all emitter sources on the monitored spectrum
static bool se_running = false;
static TaskHandle_t se_task = nullptr;
static uint32_t se_count = 0;
static uint32_t se_errors = 0;

static void se_run(void *) {
  se_count = 0;
  se_errors = 0;
  while (se_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    se_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  se_task = nullptr;
  vTaskDelete(nullptr);
}

static bool se_start(const String &q) {
  if (se_running)
    return false;
  se_running = true;
  xTaskCreate(se_run, "source_enumeration", 4096, nullptr, 5, &se_task);
  return true;
}

static void se_stop() {
  se_running = false;
}

static void se_routes() {
  extern WebServer server;
  server.on("/api/source enumeration/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("source enumeration", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/source enumeration/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("source enumeration");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/source enumeration/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(se_running ? 1 : 0) + ",\"count\":" + String(se_count) +
                    ",\"errors\":" + String(se_errors) + "}");
  });
}
