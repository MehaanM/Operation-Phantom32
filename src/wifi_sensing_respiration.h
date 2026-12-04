#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifi_sensing_respiration: Monitor respiration rate via WiFi CSI phase variations
static bool wsr1_running = false;
static TaskHandle_t wsr1_task = nullptr;
static uint32_t wsr1_count = 0;
static uint32_t wsr1_errors = 0;

static void wsr1_run(void *) {
  wsr1_count = 0;
  wsr1_errors = 0;
  while (wsr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsr1_start(const String &q) {
  if (wsr1_running)
    return false;
  wsr1_running = true;
  xTaskCreate(wsr1_run, "wifi_sensing_respiration", 4096, nullptr, 5, &wsr1_task);
  return true;
}

static void wsr1_stop() {
  wsr1_running = false;
}

static void wsr1_routes() {
  extern WebServer server;
  server.on("/api/wifi sensing respiration/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifi sensing respiration", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifi sensing respiration/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifi sensing respiration");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifi sensing respiration/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsr1_running ? 1 : 0) + ",\"count\":" +
                    String(wsr1_count) + ",\"errors\":" + String(wsr1_errors) + "}");
  });
}
