#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// airtime_fairness_check: Audit airtime fairness implementation across the channel
static bool afc_running = false;
static TaskHandle_t afc_task = nullptr;
static uint32_t afc_count = 0;
static uint32_t afc_errors = 0;

static void afc_run(void *) {
  afc_count = 0;
  afc_errors = 0;
  while (afc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    afc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  afc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool afc_start(const String &q) {
  if (afc_running)
    return false;
  afc_running = true;
  xTaskCreate(afc_run, "airtime_fairness_check", 4096, nullptr, 5, &afc_task);
  return true;
}

static void afc_stop() {
  afc_running = false;
}

static void afc_routes() {
  extern WebServer server;
  server.on("/api/airtime fairness check/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("airtime fairness check", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/airtime fairness check/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("airtime fairness check");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/airtime fairness check/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(afc_running ? 1 : 0) + ",\"count\":" + String(afc_count) +
                    ",\"errors\":" + String(afc_errors) + "}");
  });
}
