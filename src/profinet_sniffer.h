#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// profinet_sniffer: Passive PROFINET RT/IRT traffic sniffer
static bool ps2_running = false;
static TaskHandle_t ps2_task = nullptr;
static uint32_t ps2_count = 0;
static uint32_t ps2_errors = 0;

static void ps2_run(void *) {
  ps2_count = 0;
  ps2_errors = 0;
  while (ps2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ps2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ps2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ps2_start(const String &q) {
  if (ps2_running)
    return false;
  ps2_running = true;
  xTaskCreate(ps2_run, "profinet_sniffer", 4096, nullptr, 5, &ps2_task);
  return true;
}

static void ps2_stop() {
  ps2_running = false;
}

static void ps2_routes() {
  extern WebServer server;
  server.on("/api/profinet sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("profinet sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/profinet sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("profinet sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/profinet sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ps2_running ? 1 : 0) + ",\"count\":" + String(ps2_count) +
                    ",\"errors\":" + String(ps2_errors) + "}");
  });
}
