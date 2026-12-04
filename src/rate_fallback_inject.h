#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rate_fallback_inject: Inject low-rate frames to trigger rate fallback on the AP
static bool rfi_running = false;
static TaskHandle_t rfi_task = nullptr;
static uint32_t rfi_count = 0;
static uint32_t rfi_errors = 0;

static void rfi_run(void *) {
  rfi_count = 0;
  rfi_errors = 0;
  while (rfi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rfi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rfi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rfi_start(const String &q) {
  if (rfi_running)
    return false;
  rfi_running = true;
  xTaskCreate(rfi_run, "rate_fallback_inject", 4096, nullptr, 5, &rfi_task);
  return true;
}

static void rfi_stop() {
  rfi_running = false;
}

static void rfi_routes() {
  extern WebServer server;
  server.on("/api/rate fallback inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rate fallback inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rate fallback inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rate fallback inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rate fallback inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rfi_running ? 1 : 0) + ",\"count\":" + String(rfi_count) +
                    ",\"errors\":" + String(rfi_errors) + "}");
  });
}
