#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_stress_test: Stress test channel by maximising channel utilization
static bool cst_running = false;
static TaskHandle_t cst_task = nullptr;
static uint32_t cst_count = 0;
static uint32_t cst_errors = 0;

static void cst_run(void *) {
  cst_count = 0;
  cst_errors = 0;
  while (cst_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cst_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cst_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cst_start(const String &q) {
  if (cst_running)
    return false;
  cst_running = true;
  xTaskCreate(cst_run, "channel_stress_test", 4096, nullptr, 5, &cst_task);
  return true;
}

static void cst_stop() {
  cst_running = false;
}

static void cst_routes() {
  extern WebServer server;
  server.on("/api/channel stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cst_running ? 1 : 0) + ",\"count\":" + String(cst_count) +
                    ",\"errors\":" + String(cst_errors) + "}");
  });
}
