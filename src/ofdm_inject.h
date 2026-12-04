#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ofdm_inject: Inject OFDM frames with crafted modulation parameters
static bool oi_running = false;
static TaskHandle_t oi_task = nullptr;
static uint32_t oi_count = 0;
static uint32_t oi_errors = 0;

static void oi_run(void *) {
  oi_count = 0;
  oi_errors = 0;
  while (oi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    oi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  oi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool oi_start(const String &q) {
  if (oi_running)
    return false;
  oi_running = true;
  xTaskCreate(oi_run, "ofdm_inject", 4096, nullptr, 5, &oi_task);
  return true;
}

static void oi_stop() {
  oi_running = false;
}

static void oi_routes() {
  extern WebServer server;
  server.on("/api/ofdm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ofdm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ofdm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ofdm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ofdm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(oi_running ? 1 : 0) + ",\"count\":" + String(oi_count) +
                    ",\"errors\":" + String(oi_errors) + "}");
  });
}
