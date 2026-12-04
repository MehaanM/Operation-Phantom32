#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// power_mgmt_inject: Inject power management bit manipulations
static bool pmi_running = false;
static TaskHandle_t pmi_task = nullptr;
static uint32_t pmi_count = 0;
static uint32_t pmi_errors = 0;

static void pmi_run(void *) {
  pmi_count = 0;
  pmi_errors = 0;
  while (pmi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pmi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pmi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pmi_start(const String &q) {
  if (pmi_running)
    return false;
  pmi_running = true;
  xTaskCreate(pmi_run, "power_mgmt_inject", 4096, nullptr, 5, &pmi_task);
  return true;
}

static void pmi_stop() {
  pmi_running = false;
}

static void pmi_routes() {
  extern WebServer server;
  server.on("/api/power mgmt inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("power mgmt inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/power mgmt inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("power mgmt inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/power mgmt inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pmi_running ? 1 : 0) + ",\"count\":" + String(pmi_count) +
                    ",\"errors\":" + String(pmi_errors) + "}");
  });
}
