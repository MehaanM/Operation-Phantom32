#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cts_flood: Inject CTS frames to simulate a busy channel
static bool cf_running = false;
static TaskHandle_t cf_task = nullptr;
static uint32_t cf_count = 0;
static uint32_t cf_errors = 0;

static void cf_run(void *) {
  cf_count = 0;
  cf_errors = 0;
  while (cf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cf_start(const String &q) {
  if (cf_running)
    return false;
  cf_running = true;
  xTaskCreate(cf_run, "cts_flood", 4096, nullptr, 5, &cf_task);
  return true;
}

static void cf_stop() {
  cf_running = false;
}

static void cf_routes() {
  extern WebServer server;
  server.on("/api/cts flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cts flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cts flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cts flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cts flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cf_running ? 1 : 0) + ",\"count\":" + String(cf_count) +
                    ",\"errors\":" + String(cf_errors) + "}");
  });
}
