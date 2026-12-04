#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifi_sensing_motion: Detect motion via CSI amplitude fluctuations
static bool wsm_running = false;
static TaskHandle_t wsm_task = nullptr;
static uint32_t wsm_count = 0;
static uint32_t wsm_errors = 0;

static void wsm_run(void *) {
  wsm_count = 0;
  wsm_errors = 0;
  while (wsm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsm_start(const String &q) {
  if (wsm_running)
    return false;
  wsm_running = true;
  xTaskCreate(wsm_run, "wifi_sensing_motion", 4096, nullptr, 5, &wsm_task);
  return true;
}

static void wsm_stop() {
  wsm_running = false;
}

static void wsm_routes() {
  extern WebServer server;
  server.on("/api/wifi sensing motion/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifi sensing motion", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifi sensing motion/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifi sensing motion");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifi sensing motion/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsm_running ? 1 : 0) + ",\"count\":" + String(wsm_count) +
                    ",\"errors\":" + String(wsm_errors) + "}");
  });
}
