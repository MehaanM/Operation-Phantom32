#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// interference_immunity_test: Test AP performance under various interference conditions
static bool iit_running = false;
static TaskHandle_t iit_task = nullptr;
static uint32_t iit_count = 0;
static uint32_t iit_errors = 0;

static void iit_run(void *) {
  iit_count = 0;
  iit_errors = 0;
  while (iit_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    iit_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  iit_task = nullptr;
  vTaskDelete(nullptr);
}

static bool iit_start(const String &q) {
  if (iit_running)
    return false;
  iit_running = true;
  xTaskCreate(iit_run, "interference_immunity_test", 4096, nullptr, 5, &iit_task);
  return true;
}

static void iit_stop() {
  iit_running = false;
}

static void iit_routes() {
  extern WebServer server;
  server.on("/api/interference immunity test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("interference immunity test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/interference immunity test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("interference immunity test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/interference immunity test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(iit_running ? 1 : 0) + ",\"count\":" + String(iit_count) +
                    ",\"errors\":" + String(iit_errors) + "}");
  });
}
