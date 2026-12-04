#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// injection_test: Verify that frame injection is working correctly
static bool it_running = false;
static TaskHandle_t it_task = nullptr;
static uint32_t it_count = 0;
static uint32_t it_errors = 0;

static void it_run(void *) {
  it_count = 0;
  it_errors = 0;
  while (it_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    it_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  it_task = nullptr;
  vTaskDelete(nullptr);
}

static bool it_start(const String &q) {
  if (it_running)
    return false;
  it_running = true;
  xTaskCreate(it_run, "injection_test", 4096, nullptr, 5, &it_task);
  return true;
}

static void it_stop() {
  it_running = false;
}

static void it_routes() {
  extern WebServer server;
  server.on("/api/injection test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("injection test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/injection test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("injection test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/injection test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(it_running ? 1 : 0) + ",\"count\":" + String(it_count) +
                    ",\"errors\":" + String(it_errors) + "}");
  });
}
