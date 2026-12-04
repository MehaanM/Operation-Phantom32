#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wfd_scan: Scan for Wi-Fi Display (Miracast) device advertisements
static bool ws1_running = false;
static TaskHandle_t ws1_task = nullptr;
static uint32_t ws1_count = 0;
static uint32_t ws1_errors = 0;

static void ws1_run(void *) {
  ws1_count = 0;
  ws1_errors = 0;
  while (ws1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ws1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ws1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ws1_start(const String &q) {
  if (ws1_running)
    return false;
  ws1_running = true;
  xTaskCreate(ws1_run, "wfd_scan", 4096, nullptr, 5, &ws1_task);
  return true;
}

static void ws1_stop() {
  ws1_running = false;
}

static void ws1_routes() {
  extern WebServer server;
  server.on("/api/wfd scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wfd scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wfd scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wfd scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wfd scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ws1_running ? 1 : 0) + ",\"count\":" + String(ws1_count) +
                    ",\"errors\":" + String(ws1_errors) + "}");
  });
}
