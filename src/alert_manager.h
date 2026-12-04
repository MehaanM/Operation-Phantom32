#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// alert_manager: Centralized alert management and prioritization engine
static bool am_running = false;
static TaskHandle_t am_task = nullptr;
static uint32_t am_count = 0;
static uint32_t am_errors = 0;

static void am_run(void *) {
  am_count = 0;
  am_errors = 0;
  while (am_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    am_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  am_task = nullptr;
  vTaskDelete(nullptr);
}

static bool am_start(const String &q) {
  if (am_running)
    return false;
  am_running = true;
  xTaskCreate(am_run, "alert_manager", 4096, nullptr, 5, &am_task);
  return true;
}

static void am_stop() {
  am_running = false;
}

static void am_routes() {
  extern WebServer server;
  server.on("/api/alert manager/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("alert manager", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/alert manager/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("alert manager");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/alert manager/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(am_running ? 1 : 0) + ",\"count\":" + String(am_count) +
                    ",\"errors\":" + String(am_errors) + "}");
  });
}
