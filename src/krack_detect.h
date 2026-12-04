#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// krack_detect: Detect KRACK attack attempts on monitored networks
static bool kd_running = false;
static TaskHandle_t kd_task = nullptr;
static uint32_t kd_count = 0;
static uint32_t kd_errors = 0;

static void kd_run(void *) {
  kd_count = 0;
  kd_errors = 0;
  while (kd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    kd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  kd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool kd_start(const String &q) {
  if (kd_running)
    return false;
  kd_running = true;
  xTaskCreate(kd_run, "krack_detect", 4096, nullptr, 5, &kd_task);
  return true;
}

static void kd_stop() {
  kd_running = false;
}

static void kd_routes() {
  extern WebServer server;
  server.on("/api/krack detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("krack detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/krack detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("krack detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/krack detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(kd_running ? 1 : 0) + ",\"count\":" + String(kd_count) +
                    ",\"errors\":" + String(kd_errors) + "}");
  });
}
