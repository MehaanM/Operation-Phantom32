#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mab_spoof: Spoof MAC Address Bypass auth with whitelisted MACs
static bool ms6_running = false;
static TaskHandle_t ms6_task = nullptr;
static uint32_t ms6_count = 0;
static uint32_t ms6_errors = 0;

static void ms6_run(void *) {
  ms6_count = 0;
  ms6_errors = 0;
  while (ms6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms6_start(const String &q) {
  if (ms6_running)
    return false;
  ms6_running = true;
  xTaskCreate(ms6_run, "mab_spoof", 4096, nullptr, 5, &ms6_task);
  return true;
}

static void ms6_stop() {
  ms6_running = false;
}

static void ms6_routes() {
  extern WebServer server;
  server.on("/api/mab spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mab spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mab spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mab spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mab spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms6_running ? 1 : 0) + ",\"count\":" + String(ms6_count) +
                    ",\"errors\":" + String(ms6_errors) + "}");
  });
}
