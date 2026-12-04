#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// action_spoof: Forge action frames with arbitrary body content
static bool as2_running = false;
static TaskHandle_t as2_task = nullptr;
static uint32_t as2_count = 0;
static uint32_t as2_errors = 0;

static void as2_run(void *) {
  as2_count = 0;
  as2_errors = 0;
  while (as2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as2_start(const String &q) {
  if (as2_running)
    return false;
  as2_running = true;
  xTaskCreate(as2_run, "action_spoof", 4096, nullptr, 5, &as2_task);
  return true;
}

static void as2_stop() {
  as2_running = false;
}

static void as2_routes() {
  extern WebServer server;
  server.on("/api/action spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("action spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/action spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("action spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/action spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as2_running ? 1 : 0) + ",\"count\":" + String(as2_count) +
                    ",\"errors\":" + String(as2_errors) + "}");
  });
}
