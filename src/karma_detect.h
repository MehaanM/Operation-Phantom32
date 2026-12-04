#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// karma_detect: Detect karma/SSID-harvesting attacks against probing clients
static bool kd1_running = false;
static TaskHandle_t kd1_task = nullptr;
static uint32_t kd1_count = 0;
static uint32_t kd1_errors = 0;

static void kd1_run(void *) {
  kd1_count = 0;
  kd1_errors = 0;
  while (kd1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    kd1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  kd1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool kd1_start(const String &q) {
  if (kd1_running)
    return false;
  kd1_running = true;
  xTaskCreate(kd1_run, "karma_detect", 4096, nullptr, 5, &kd1_task);
  return true;
}

static void kd1_stop() {
  kd1_running = false;
}

static void kd1_routes() {
  extern WebServer server;
  server.on("/api/karma detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("karma detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/karma detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("karma detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/karma detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(kd1_running ? 1 : 0) + ",\"count\":" + String(kd1_count) +
                    ",\"errors\":" + String(kd1_errors) + "}");
  });
}
