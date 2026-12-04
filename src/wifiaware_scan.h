#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wifiaware_scan: Scan for Wi-Fi Aware (NAN) publish/subscribe sessions
static bool ws_running = false;
static TaskHandle_t ws_task = nullptr;
static uint32_t ws_count = 0;
static uint32_t ws_errors = 0;

static void ws_run(void *) {
  ws_count = 0;
  ws_errors = 0;
  while (ws_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ws_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ws_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ws_start(const String &q) {
  if (ws_running)
    return false;
  ws_running = true;
  xTaskCreate(ws_run, "wifiaware_scan", 4096, nullptr, 5, &ws_task);
  return true;
}

static void ws_stop() {
  ws_running = false;
}

static void ws_routes() {
  extern WebServer server;
  server.on("/api/wifiaware scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wifiaware scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wifiaware scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wifiaware scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wifiaware scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ws_running ? 1 : 0) + ",\"count\":" + String(ws_count) +
                    ",\"errors\":" + String(ws_errors) + "}");
  });
}
