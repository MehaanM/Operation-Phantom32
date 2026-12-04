#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pspoll_spoof: Spoof PS-Poll frames to drain AP buffer and consume airtime
static bool ps1_running = false;
static TaskHandle_t ps1_task = nullptr;
static uint32_t ps1_count = 0;
static uint32_t ps1_errors = 0;

static void ps1_run(void *) {
  ps1_count = 0;
  ps1_errors = 0;
  while (ps1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ps1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ps1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ps1_start(const String &q) {
  if (ps1_running)
    return false;
  ps1_running = true;
  xTaskCreate(ps1_run, "pspoll_spoof", 4096, nullptr, 5, &ps1_task);
  return true;
}

static void ps1_stop() {
  ps1_running = false;
}

static void ps1_routes() {
  extern WebServer server;
  server.on("/api/pspoll spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pspoll spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pspoll spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pspoll spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pspoll spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ps1_running ? 1 : 0) + ",\"count\":" + String(ps1_count) +
                    ",\"errors\":" + String(ps1_errors) + "}");
  });
}
