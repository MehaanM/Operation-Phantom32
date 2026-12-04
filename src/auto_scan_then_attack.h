#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auto_scan_then_attack: Scan environment then automatically select best attack
static bool asta_running = false;
static TaskHandle_t asta_task = nullptr;
static uint32_t asta_count = 0;
static uint32_t asta_errors = 0;

static void asta_run(void *) {
  asta_count = 0;
  asta_errors = 0;
  while (asta_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    asta_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  asta_task = nullptr;
  vTaskDelete(nullptr);
}

static bool asta_start(const String &q) {
  if (asta_running)
    return false;
  asta_running = true;
  xTaskCreate(asta_run, "auto_scan_then_attack", 4096, nullptr, 5, &asta_task);
  return true;
}

static void asta_stop() {
  asta_running = false;
}

static void asta_routes() {
  extern WebServer server;
  server.on("/api/auto scan then attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auto scan then attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auto scan then attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auto scan then attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auto scan then attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(asta_running ? 1 : 0) + ",\"count\":" +
                    String(asta_count) + ",\"errors\":" + String(asta_errors) + "}");
  });
}
