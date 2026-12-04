#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mbus_inject: Inject M-Bus frames to smart meters
static bool mi4_running = false;
static TaskHandle_t mi4_task = nullptr;
static uint32_t mi4_count = 0;
static uint32_t mi4_errors = 0;

static void mi4_run(void *) {
  mi4_count = 0;
  mi4_errors = 0;
  while (mi4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi4_start(const String &q) {
  if (mi4_running)
    return false;
  mi4_running = true;
  xTaskCreate(mi4_run, "mbus_inject", 4096, nullptr, 5, &mi4_task);
  return true;
}

static void mi4_stop() {
  mi4_running = false;
}

static void mi4_routes() {
  extern WebServer server;
  server.on("/api/mbus inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mbus inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mbus inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mbus inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mbus inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi4_running ? 1 : 0) + ",\"count\":" + String(mi4_count) +
                    ",\"errors\":" + String(mi4_errors) + "}");
  });
}
