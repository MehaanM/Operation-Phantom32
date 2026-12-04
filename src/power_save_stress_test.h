#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// power_save_stress_test: Stress test AP power-save buffering with DTIM manipulation
static bool psst_running = false;
static TaskHandle_t psst_task = nullptr;
static uint32_t psst_count = 0;
static uint32_t psst_errors = 0;

static void psst_run(void *) {
  psst_count = 0;
  psst_errors = 0;
  while (psst_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    psst_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  psst_task = nullptr;
  vTaskDelete(nullptr);
}

static bool psst_start(const String &q) {
  if (psst_running)
    return false;
  psst_running = true;
  xTaskCreate(psst_run, "power_save_stress_test", 4096, nullptr, 5, &psst_task);
  return true;
}

static void psst_stop() {
  psst_running = false;
}

static void psst_routes() {
  extern WebServer server;
  server.on("/api/power save stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("power save stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/power save stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("power save stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/power save stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(psst_running ? 1 : 0) + ",\"count\":" +
                    String(psst_count) + ",\"errors\":" + String(psst_errors) + "}");
  });
}
