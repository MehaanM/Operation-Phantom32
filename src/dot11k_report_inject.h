#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11k_report_inject: Inject forged 802.11k neighbor report responses
static bool dri_running = false;
static TaskHandle_t dri_task = nullptr;
static uint32_t dri_count = 0;
static uint32_t dri_errors = 0;

static void dri_run(void *) {
  dri_count = 0;
  dri_errors = 0;
  while (dri_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dri_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dri_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dri_start(const String &q) {
  if (dri_running)
    return false;
  dri_running = true;
  xTaskCreate(dri_run, "dot11k_report_inject", 4096, nullptr, 5, &dri_task);
  return true;
}

static void dri_stop() {
  dri_running = false;
}

static void dri_routes() {
  extern WebServer server;
  server.on("/api/dot11k report inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11k report inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11k report inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11k report inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11k report inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dri_running ? 1 : 0) + ",\"count\":" + String(dri_count) +
                    ",\"errors\":" + String(dri_errors) + "}");
  });
}
