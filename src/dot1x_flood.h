#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot1x_flood: Flood 802.1X authenticator with EAP-Start frames
static bool c3_023_running = false;
static TaskHandle_t c3_023_task = nullptr;
static uint32_t c3_023_count = 0;
static uint32_t c3_023_errors = 0;

static void c3_023_run(void *) {
  c3_023_count = 0;
  c3_023_errors = 0;
  while (c3_023_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_023_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_023_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_023_start(const String &q) {
  if (c3_023_running)
    return false;
  c3_023_running = true;
  xTaskCreate(c3_023_run, "dot1x_flood", 4096, nullptr, 5, &c3_023_task);
  return true;
}

static void c3_023_stop() {
  c3_023_running = false;
}

static void c3_023_routes() {
  extern WebServer server;
  server.on("/api/dot1x flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot1x flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot1x flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot1x flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot1x flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_023_running ? 1 : 0) + ",\"count\":" +
                    String(c3_023_count) + ",\"errors\":" + String(c3_023_errors) + "}");
  });
}
