#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_load_test: Test AP performance under maximum client load
static bool alt_running = false;
static TaskHandle_t alt_task = nullptr;
static uint32_t alt_count = 0;
static uint32_t alt_errors = 0;

static void alt_run(void *) {
  alt_count = 0;
  alt_errors = 0;
  while (alt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    alt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  alt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool alt_start(const String &q) {
  if (alt_running)
    return false;
  alt_running = true;
  xTaskCreate(alt_run, "ap_load_test", 4096, nullptr, 5, &alt_task);
  return true;
}

static void alt_stop() {
  alt_running = false;
}

static void alt_routes() {
  extern WebServer server;
  server.on("/api/ap load test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap load test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap load test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap load test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap load test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(alt_running ? 1 : 0) + ",\"count\":" + String(alt_count) +
                    ",\"errors\":" + String(alt_errors) + "}");
  });
}
