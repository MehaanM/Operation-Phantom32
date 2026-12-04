#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sleep_manager: Intelligent sleep manager with network-triggered wake
static bool sm_running = false;
static TaskHandle_t sm_task = nullptr;
static uint32_t sm_count = 0;
static uint32_t sm_errors = 0;

static void sm_run(void *) {
  sm_count = 0;
  sm_errors = 0;
  while (sm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sm_start(const String &q) {
  if (sm_running)
    return false;
  sm_running = true;
  xTaskCreate(sm_run, "sleep_manager", 4096, nullptr, 5, &sm_task);
  return true;
}

static void sm_stop() {
  sm_running = false;
}

static void sm_routes() {
  extern WebServer server;
  server.on("/api/sleep manager/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sleep manager", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sleep manager/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sleep manager");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sleep manager/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sm_running ? 1 : 0) + ",\"count\":" + String(sm_count) +
                    ",\"errors\":" + String(sm_errors) + "}");
  });
}
