#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifi_sensing_gesture: Classify hand gestures via fine-grained CSI analysis
static bool wsg_running = false;
static TaskHandle_t wsg_task = nullptr;
static uint32_t wsg_count = 0;
static uint32_t wsg_errors = 0;

static void wsg_run(void *) {
  wsg_count = 0;
  wsg_errors = 0;
  while (wsg_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsg_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsg_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsg_start(const String &q) {
  if (wsg_running)
    return false;
  wsg_running = true;
  xTaskCreate(wsg_run, "wifi_sensing_gesture", 4096, nullptr, 5, &wsg_task);
  return true;
}

static void wsg_stop() {
  wsg_running = false;
}

static void wsg_routes() {
  extern WebServer server;
  server.on("/api/wifi sensing gesture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifi sensing gesture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifi sensing gesture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifi sensing gesture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifi sensing gesture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsg_running ? 1 : 0) + ",\"count\":" + String(wsg_count) +
                    ",\"errors\":" + String(wsg_errors) + "}");
  });
}
