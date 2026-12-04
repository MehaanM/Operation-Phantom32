#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auto_attack_sequence: Execute a pre-programmed attack sequence automatically
static bool aas_running = false;
static TaskHandle_t aas_task = nullptr;
static uint32_t aas_count = 0;
static uint32_t aas_errors = 0;

static void aas_run(void *) {
  aas_count = 0;
  aas_errors = 0;
  while (aas_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    aas_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  aas_task = nullptr;
  vTaskDelete(nullptr);
}

static bool aas_start(const String &q) {
  if (aas_running)
    return false;
  aas_running = true;
  xTaskCreate(aas_run, "auto_attack_sequence", 4096, nullptr, 5, &aas_task);
  return true;
}

static void aas_stop() {
  aas_running = false;
}

static void aas_routes() {
  extern WebServer server;
  server.on("/api/auto attack sequence/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auto attack sequence", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auto attack sequence/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auto attack sequence");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auto attack sequence/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(aas_running ? 1 : 0) + ",\"count\":" + String(aas_count) +
                    ",\"errors\":" + String(aas_errors) + "}");
  });
}
