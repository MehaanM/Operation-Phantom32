#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// elint_collector: Electronic intelligence collection from WiFi emissions
static bool ec1_running = false;
static TaskHandle_t ec1_task = nullptr;
static uint32_t ec1_count = 0;
static uint32_t ec1_errors = 0;

static void ec1_run(void *) {
  ec1_count = 0;
  ec1_errors = 0;
  while (ec1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ec1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ec1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ec1_start(const String &q) {
  if (ec1_running)
    return false;
  ec1_running = true;
  xTaskCreate(ec1_run, "elint_collector", 4096, nullptr, 5, &ec1_task);
  return true;
}

static void ec1_stop() {
  ec1_running = false;
}

static void ec1_routes() {
  extern WebServer server;
  server.on("/api/elint collector/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("elint collector", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/elint collector/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("elint collector");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/elint collector/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ec1_running ? 1 : 0) + ",\"count\":" + String(ec1_count) +
                    ",\"errors\":" + String(ec1_errors) + "}");
  });
}
