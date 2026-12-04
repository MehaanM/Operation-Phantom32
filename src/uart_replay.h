#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uart_replay: Replay a command script from UART input
static bool ur_running = false;
static TaskHandle_t ur_task = nullptr;
static uint32_t ur_count = 0;
static uint32_t ur_errors = 0;

static void ur_run(void *) {
  ur_count = 0;
  ur_errors = 0;
  while (ur_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ur_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ur_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ur_start(const String &q) {
  if (ur_running)
    return false;
  ur_running = true;
  xTaskCreate(ur_run, "uart_replay", 4096, nullptr, 5, &ur_task);
  return true;
}

static void ur_stop() {
  ur_running = false;
}

static void ur_routes() {
  extern WebServer server;
  server.on("/api/uart replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uart replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uart replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uart replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uart replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ur_running ? 1 : 0) + ",\"count\":" + String(ur_count) +
                    ",\"errors\":" + String(ur_errors) + "}");
  });
}
