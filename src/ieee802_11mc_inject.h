#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_11mc_inject: Inject 802.11mc FTM request frames
static bool i1i5_running = false;
static TaskHandle_t i1i5_task = nullptr;
static uint32_t i1i5_count = 0;
static uint32_t i1i5_errors = 0;

static void i1i5_run(void *) {
  i1i5_count = 0;
  i1i5_errors = 0;
  while (i1i5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    i1i5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  i1i5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool i1i5_start(const String &q) {
  if (i1i5_running)
    return false;
  i1i5_running = true;
  xTaskCreate(i1i5_run, "ieee802_11mc_inject", 4096, nullptr, 5, &i1i5_task);
  return true;
}

static void i1i5_stop() {
  i1i5_running = false;
}

static void i1i5_routes() {
  extern WebServer server;
  server.on("/api/ieee802 11mc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 11mc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 11mc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 11mc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 11mc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(i1i5_running ? 1 : 0) + ",\"count\":" +
                    String(i1i5_count) + ",\"errors\":" + String(i1i5_errors) + "}");
  });
}
