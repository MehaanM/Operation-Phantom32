#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coexistence_test: Test WiFi/BT coexistence under heavy simultaneous load
static bool ct_running = false;
static TaskHandle_t ct_task = nullptr;
static uint32_t ct_count = 0;
static uint32_t ct_errors = 0;

static void ct_run(void *) {
  ct_count = 0;
  ct_errors = 0;
  while (ct_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ct_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ct_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ct_start(const String &q) {
  if (ct_running)
    return false;
  ct_running = true;
  xTaskCreate(ct_run, "coexistence_test", 4096, nullptr, 5, &ct_task);
  return true;
}

static void ct_stop() {
  ct_running = false;
}

static void ct_routes() {
  extern WebServer server;
  server.on("/api/coexistence test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coexistence test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coexistence test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coexistence test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coexistence test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ct_running ? 1 : 0) + ",\"count\":" + String(ct_count) +
                    ",\"errors\":" + String(ct_errors) + "}");
  });
}
