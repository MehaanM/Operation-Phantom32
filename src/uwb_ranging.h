#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uwb_ranging: Perform UWB distance ranging measurements
static bool ur1_running = false;
static TaskHandle_t ur1_task = nullptr;
static uint32_t ur1_count = 0;
static uint32_t ur1_errors = 0;

static void ur1_run(void *) {
  ur1_count = 0;
  ur1_errors = 0;
  while (ur1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ur1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ur1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ur1_start(const String &q) {
  if (ur1_running)
    return false;
  ur1_running = true;
  xTaskCreate(ur1_run, "uwb_ranging", 4096, nullptr, 5, &ur1_task);
  return true;
}

static void ur1_stop() {
  ur1_running = false;
}

static void ur1_routes() {
  extern WebServer server;
  server.on("/api/uwb ranging/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uwb ranging", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uwb ranging/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uwb ranging");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uwb ranging/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ur1_running ? 1 : 0) + ",\"count\":" + String(ur1_count) +
                    ",\"errors\":" + String(ur1_errors) + "}");
  });
}
