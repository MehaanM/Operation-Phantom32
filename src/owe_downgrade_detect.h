#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// owe_downgrade_detect: Detect OWE downgrade attacks to open networks
static bool odd_running = false;
static TaskHandle_t odd_task = nullptr;
static uint32_t odd_count = 0;
static uint32_t odd_errors = 0;

static void odd_run(void *) {
  odd_count = 0;
  odd_errors = 0;
  while (odd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    odd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  odd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool odd_start(const String &q) {
  if (odd_running)
    return false;
  odd_running = true;
  xTaskCreate(odd_run, "owe_downgrade_detect", 4096, nullptr, 5, &odd_task);
  return true;
}

static void odd_stop() {
  odd_running = false;
}

static void odd_routes() {
  extern WebServer server;
  server.on("/api/owe downgrade detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("owe downgrade detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/owe downgrade detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("owe downgrade detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/owe downgrade detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(odd_running ? 1 : 0) + ",\"count\":" + String(odd_count) +
                    ",\"errors\":" + String(odd_errors) + "}");
  });
}
