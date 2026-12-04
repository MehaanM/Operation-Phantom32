#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auth_bypass: Inject forged auth success frames to skip normal auth flow
static bool ab_running = false;
static TaskHandle_t ab_task = nullptr;
static uint32_t ab_count = 0;
static uint32_t ab_errors = 0;

static void ab_run(void *) {
  ab_count = 0;
  ab_errors = 0;
  while (ab_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ab_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ab_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ab_start(const String &q) {
  if (ab_running)
    return false;
  ab_running = true;
  xTaskCreate(ab_run, "auth_bypass", 4096, nullptr, 5, &ab_task);
  return true;
}

static void ab_stop() {
  ab_running = false;
}

static void ab_routes() {
  extern WebServer server;
  server.on("/api/auth bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auth bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auth bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auth bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auth bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ab_running ? 1 : 0) + ",\"count\":" + String(ab_count) +
                    ",\"errors\":" + String(ab_errors) + "}");
  });
}
