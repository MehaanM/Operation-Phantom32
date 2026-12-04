#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wearable_track: Track wearable devices by BLE/WiFi advertisement patterns
static bool wt_running = false;
static TaskHandle_t wt_task = nullptr;
static uint32_t wt_count = 0;
static uint32_t wt_errors = 0;

static void wt_run(void *) {
  wt_count = 0;
  wt_errors = 0;
  while (wt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wt_start(const String &q) {
  if (wt_running)
    return false;
  wt_running = true;
  xTaskCreate(wt_run, "wearable_track", 4096, nullptr, 5, &wt_task);
  return true;
}

static void wt_stop() {
  wt_running = false;
}

static void wt_routes() {
  extern WebServer server;
  server.on("/api/wearable track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wearable track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wearable track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wearable track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wearable track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wt_running ? 1 : 0) + ",\"count\":" + String(wt_count) +
                    ",\"errors\":" + String(wt_errors) + "}");
  });
}
