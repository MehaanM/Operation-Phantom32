#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spectrum_mgmt_inject: Inject Spectrum Management action frames
static bool smi_running = false;
static TaskHandle_t smi_task = nullptr;
static uint32_t smi_count = 0;
static uint32_t smi_errors = 0;

static void smi_run(void *) {
  smi_count = 0;
  smi_errors = 0;
  while (smi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    smi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  smi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool smi_start(const String &q) {
  if (smi_running)
    return false;
  smi_running = true;
  xTaskCreate(smi_run, "spectrum_mgmt_inject", 4096, nullptr, 5, &smi_task);
  return true;
}

static void smi_stop() {
  smi_running = false;
}

static void smi_routes() {
  extern WebServer server;
  server.on("/api/spectrum mgmt inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spectrum mgmt inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spectrum mgmt inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spectrum mgmt inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spectrum mgmt inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(smi_running ? 1 : 0) + ",\"count\":" + String(smi_count) +
                    ",\"errors\":" + String(smi_errors) + "}");
  });
}
