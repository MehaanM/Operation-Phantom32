#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_stress_test: Stress test station firmware with multi-attack flood
static bool sst_running = false;
static TaskHandle_t sst_task = nullptr;
static uint32_t sst_count = 0;
static uint32_t sst_errors = 0;

static void sst_run(void *) {
  sst_count = 0;
  sst_errors = 0;
  while (sst_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sst_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sst_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sst_start(const String &q) {
  if (sst_running)
    return false;
  sst_running = true;
  xTaskCreate(sst_run, "sta_stress_test", 4096, nullptr, 5, &sst_task);
  return true;
}

static void sst_stop() {
  sst_running = false;
}

static void sst_routes() {
  extern WebServer server;
  server.on("/api/sta stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sst_running ? 1 : 0) + ",\"count\":" + String(sst_count) +
                    ",\"errors\":" + String(sst_errors) + "}");
  });
}
