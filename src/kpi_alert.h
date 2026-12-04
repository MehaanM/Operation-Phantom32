#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// kpi_alert: Alert when KPI thresholds are breached
static bool ka1_running = false;
static TaskHandle_t ka1_task = nullptr;
static uint32_t ka1_count = 0;
static uint32_t ka1_errors = 0;

static void ka1_run(void *) {
  ka1_count = 0;
  ka1_errors = 0;
  while (ka1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ka1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ka1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ka1_start(const String &q) {
  if (ka1_running)
    return false;
  ka1_running = true;
  xTaskCreate(ka1_run, "kpi_alert", 4096, nullptr, 5, &ka1_task);
  return true;
}

static void ka1_stop() {
  ka1_running = false;
}

static void ka1_routes() {
  extern WebServer server;
  server.on("/api/kpi alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("kpi alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/kpi alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("kpi alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/kpi alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ka1_running ? 1 : 0) + ",\"count\":" + String(ka1_count) +
                    ",\"errors\":" + String(ka1_errors) + "}");
  });
}
