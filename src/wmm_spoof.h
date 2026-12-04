#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wmm_spoof: Spoof WMM parameters in beacon frames
static bool ws2_running = false;
static TaskHandle_t ws2_task = nullptr;
static uint32_t ws2_count = 0;
static uint32_t ws2_errors = 0;

static void ws2_run(void *) {
  ws2_count = 0;
  ws2_errors = 0;
  while (ws2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ws2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ws2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ws2_start(const String &q) {
  if (ws2_running)
    return false;
  ws2_running = true;
  xTaskCreate(ws2_run, "wmm_spoof", 4096, nullptr, 5, &ws2_task);
  return true;
}

static void ws2_stop() {
  ws2_running = false;
}

static void ws2_routes() {
  extern WebServer server;
  server.on("/api/wmm spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wmm spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wmm spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wmm spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wmm spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ws2_running ? 1 : 0) + ",\"count\":" + String(ws2_count) +
                    ",\"errors\":" + String(ws2_errors) + "}");
  });
}
