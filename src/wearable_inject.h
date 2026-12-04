#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wearable_inject: Inject BLE frames targeting wearable device profiles
static bool wi3_running = false;
static TaskHandle_t wi3_task = nullptr;
static uint32_t wi3_count = 0;
static uint32_t wi3_errors = 0;

static void wi3_run(void *) {
  wi3_count = 0;
  wi3_errors = 0;
  while (wi3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wi3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wi3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wi3_start(const String &q) {
  if (wi3_running)
    return false;
  wi3_running = true;
  xTaskCreate(wi3_run, "wearable_inject", 4096, nullptr, 5, &wi3_task);
  return true;
}

static void wi3_stop() {
  wi3_running = false;
}

static void wi3_routes() {
  extern WebServer server;
  server.on("/api/wearable inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wearable inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wearable inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wearable inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wearable inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wi3_running ? 1 : 0) + ",\"count\":" + String(wi3_count) +
                    ",\"errors\":" + String(wi3_errors) + "}");
  });
}
