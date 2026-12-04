#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// profinet_inject: Inject PROFINET PNIO frames to PLC devices
static bool pi2_running = false;
static TaskHandle_t pi2_task = nullptr;
static uint32_t pi2_count = 0;
static uint32_t pi2_errors = 0;

static void pi2_run(void *) {
  pi2_count = 0;
  pi2_errors = 0;
  while (pi2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pi2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pi2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pi2_start(const String &q) {
  if (pi2_running)
    return false;
  pi2_running = true;
  xTaskCreate(pi2_run, "profinet_inject", 4096, nullptr, 5, &pi2_task);
  return true;
}

static void pi2_stop() {
  pi2_running = false;
}

static void pi2_routes() {
  extern WebServer server;
  server.on("/api/profinet inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("profinet inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/profinet inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("profinet inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/profinet inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pi2_running ? 1 : 0) + ",\"count\":" + String(pi2_count) +
                    ",\"errors\":" + String(pi2_errors) + "}");
  });
}
