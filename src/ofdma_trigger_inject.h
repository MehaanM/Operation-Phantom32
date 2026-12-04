#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ofdma_trigger_inject: Inject OFDMA multi-user trigger frames
static bool oti_running = false;
static TaskHandle_t oti_task = nullptr;
static uint32_t oti_count = 0;
static uint32_t oti_errors = 0;

static void oti_run(void *) {
  oti_count = 0;
  oti_errors = 0;
  while (oti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    oti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  oti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool oti_start(const String &q) {
  if (oti_running)
    return false;
  oti_running = true;
  xTaskCreate(oti_run, "ofdma_trigger_inject", 4096, nullptr, 5, &oti_task);
  return true;
}

static void oti_stop() {
  oti_running = false;
}

static void oti_routes() {
  extern WebServer server;
  server.on("/api/ofdma trigger inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ofdma trigger inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ofdma trigger inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ofdma trigger inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ofdma trigger inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(oti_running ? 1 : 0) + ",\"count\":" + String(oti_count) +
                    ",\"errors\":" + String(oti_errors) + "}");
  });
}
