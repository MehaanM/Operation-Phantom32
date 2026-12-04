#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// doppler_analyzer: Doppler shift analyzer for WiFi motion detection
static bool da1_running = false;
static TaskHandle_t da1_task = nullptr;
static uint32_t da1_count = 0;
static uint32_t da1_errors = 0;

static void da1_run(void *) {
  da1_count = 0;
  da1_errors = 0;
  while (da1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    da1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  da1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool da1_start(const String &q) {
  if (da1_running)
    return false;
  da1_running = true;
  xTaskCreate(da1_run, "doppler_analyzer", 4096, nullptr, 5, &da1_task);
  return true;
}

static void da1_stop() {
  da1_running = false;
}

static void da1_routes() {
  extern WebServer server;
  server.on("/api/doppler analyzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("doppler analyzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/doppler analyzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("doppler analyzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/doppler analyzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(da1_running ? 1 : 0) + ",\"count\":" + String(da1_count) +
                    ",\"errors\":" + String(da1_errors) + "}");
  });
}
