#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// l2tp_detect: Detect L2TP VPN encapsulated frames
static bool c3_005_running = false;
static TaskHandle_t c3_005_task = nullptr;
static uint32_t c3_005_count = 0;
static uint32_t c3_005_errors = 0;

static void c3_005_run(void *) {
  c3_005_count = 0;
  c3_005_errors = 0;
  while (c3_005_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_005_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_005_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_005_start(const String &q) {
  if (c3_005_running)
    return false;
  c3_005_running = true;
  xTaskCreate(c3_005_run, "l2tp_detect", 4096, nullptr, 5, &c3_005_task);
  return true;
}

static void c3_005_stop() {
  c3_005_running = false;
}

static void c3_005_routes() {
  extern WebServer server;
  server.on("/api/l2tp detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("l2tp detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/l2tp detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("l2tp detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/l2tp detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_005_running ? 1 : 0) + ",\"count\":" +
                    String(c3_005_count) + ",\"errors\":" + String(c3_005_errors) + "}");
  });
}
