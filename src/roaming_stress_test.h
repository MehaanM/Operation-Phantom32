#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// roaming_stress_test: Stress test roaming by rapidly triggering handoffs
static bool rst_running = false;
static TaskHandle_t rst_task = nullptr;
static uint32_t rst_count = 0;
static uint32_t rst_errors = 0;

static void rst_run(void *) {
  rst_count = 0;
  rst_errors = 0;
  while (rst_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rst_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rst_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rst_start(const String &q) {
  if (rst_running)
    return false;
  rst_running = true;
  xTaskCreate(rst_run, "roaming_stress_test", 4096, nullptr, 5, &rst_task);
  return true;
}

static void rst_stop() {
  rst_running = false;
}

static void rst_routes() {
  extern WebServer server;
  server.on("/api/roaming stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("roaming stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/roaming stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("roaming stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/roaming stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rst_running ? 1 : 0) + ",\"count\":" + String(rst_count) +
                    ",\"errors\":" + String(rst_errors) + "}");
  });
}
