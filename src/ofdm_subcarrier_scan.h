#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ofdm_subcarrier_scan: Scan OFDM subcarrier usage patterns in observed frames
static bool oss_running = false;
static TaskHandle_t oss_task = nullptr;
static uint32_t oss_count = 0;
static uint32_t oss_errors = 0;

static void oss_run(void *) {
  oss_count = 0;
  oss_errors = 0;
  while (oss_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    oss_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  oss_task = nullptr;
  vTaskDelete(nullptr);
}

static bool oss_start(const String &q) {
  if (oss_running)
    return false;
  oss_running = true;
  xTaskCreate(oss_run, "ofdm_subcarrier_scan", 4096, nullptr, 5, &oss_task);
  return true;
}

static void oss_stop() {
  oss_running = false;
}

static void oss_routes() {
  extern WebServer server;
  server.on("/api/ofdm subcarrier scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ofdm subcarrier scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ofdm subcarrier scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ofdm subcarrier scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ofdm subcarrier scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(oss_running ? 1 : 0) + ",\"count\":" + String(oss_count) +
                    ",\"errors\":" + String(oss_errors) + "}");
  });
}
