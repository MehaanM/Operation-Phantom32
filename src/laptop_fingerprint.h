#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// laptop_fingerprint: Laptop-specific device fingerprinting via probe patterns
static bool lf_running = false;
static TaskHandle_t lf_task = nullptr;
static uint32_t lf_count = 0;
static uint32_t lf_errors = 0;

static void lf_run(void *) {
  lf_count = 0;
  lf_errors = 0;
  while (lf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lf_start(const String &q) {
  if (lf_running)
    return false;
  lf_running = true;
  xTaskCreate(lf_run, "laptop_fingerprint", 4096, nullptr, 5, &lf_task);
  return true;
}

static void lf_stop() {
  lf_running = false;
}

static void lf_routes() {
  extern WebServer server;
  server.on("/api/laptop fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("laptop fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/laptop fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("laptop fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/laptop fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lf_running ? 1 : 0) + ",\"count\":" + String(lf_count) +
                    ",\"errors\":" + String(lf_errors) + "}");
  });
}
