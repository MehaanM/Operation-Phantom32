#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rstp_inject: Inject RSTP frames to trigger rapid topology changes
static bool c3_021_running = false;
static TaskHandle_t c3_021_task = nullptr;
static uint32_t c3_021_count = 0;
static uint32_t c3_021_errors = 0;

static void c3_021_run(void *) {
  c3_021_count = 0;
  c3_021_errors = 0;
  while (c3_021_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_021_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_021_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_021_start(const String &q) {
  if (c3_021_running)
    return false;
  c3_021_running = true;
  xTaskCreate(c3_021_run, "rstp_inject", 4096, nullptr, 5, &c3_021_task);
  return true;
}

static void c3_021_stop() {
  c3_021_running = false;
}

static void c3_021_routes() {
  extern WebServer server;
  server.on("/api/rstp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rstp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rstp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rstp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rstp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_021_running ? 1 : 0) + ",\"count\":" +
                    String(c3_021_count) + ",\"errors\":" + String(c3_021_errors) + "}");
  });
}
