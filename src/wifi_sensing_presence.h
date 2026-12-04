#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifi_sensing_presence: Detect human presence via WiFi channel variation
static bool wsp_running = false;
static TaskHandle_t wsp_task = nullptr;
static uint32_t wsp_count = 0;
static uint32_t wsp_errors = 0;

static void wsp_run(void *) {
  wsp_count = 0;
  wsp_errors = 0;
  while (wsp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsp_start(const String &q) {
  if (wsp_running)
    return false;
  wsp_running = true;
  xTaskCreate(wsp_run, "wifi_sensing_presence", 4096, nullptr, 5, &wsp_task);
  return true;
}

static void wsp_stop() {
  wsp_running = false;
}

static void wsp_routes() {
  extern WebServer server;
  server.on("/api/wifi sensing presence/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifi sensing presence", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifi sensing presence/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifi sensing presence");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifi sensing presence/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsp_running ? 1 : 0) + ",\"count\":" + String(wsp_count) +
                    ",\"errors\":" + String(wsp_errors) + "}");
  });
}
