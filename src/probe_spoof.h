#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_spoof: Spoof probe requests as specific known client devices
static bool ps_running = false;
static TaskHandle_t ps_task = nullptr;
static uint32_t ps_count = 0;
static uint32_t ps_errors = 0;

static void ps_run(void *) {
  ps_count = 0;
  ps_errors = 0;
  while (ps_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ps_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ps_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ps_start(const String &q) {
  if (ps_running)
    return false;
  ps_running = true;
  xTaskCreate(ps_run, "probe_spoof", 4096, nullptr, 5, &ps_task);
  return true;
}

static void ps_stop() {
  ps_running = false;
}

static void ps_routes() {
  extern WebServer server;
  server.on("/api/probe spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ps_running ? 1 : 0) + ",\"count\":" + String(ps_count) +
                    ",\"errors\":" + String(ps_errors) + "}");
  });
}
