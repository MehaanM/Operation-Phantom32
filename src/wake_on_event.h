#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wake_on_event: Wake ESP32 from deep sleep on configurable network events
static bool woe_running = false;
static TaskHandle_t woe_task = nullptr;
static uint32_t woe_count = 0;
static uint32_t woe_errors = 0;

static void woe_run(void *) {
  woe_count = 0;
  woe_errors = 0;
  while (woe_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    woe_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  woe_task = nullptr;
  vTaskDelete(nullptr);
}

static bool woe_start(const String &q) {
  if (woe_running)
    return false;
  woe_running = true;
  xTaskCreate(woe_run, "wake_on_event", 4096, nullptr, 5, &woe_task);
  return true;
}

static void woe_stop() {
  woe_running = false;
}

static void woe_routes() {
  extern WebServer server;
  server.on("/api/wake on event/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wake on event", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wake on event/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wake on event");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wake on event/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(woe_running ? 1 : 0) + ",\"count\":" + String(woe_count) +
                    ",\"errors\":" + String(woe_errors) + "}");
  });
}
