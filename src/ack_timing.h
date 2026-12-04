#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ack_timing: Measure ACK timing for firmware version fingerprinting
static bool at6_running = false;
static TaskHandle_t at6_task = nullptr;
static uint32_t at6_count = 0;
static uint32_t at6_errors = 0;

static void at6_run(void *) {
  at6_count = 0;
  at6_errors = 0;
  while (at6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    at6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  at6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool at6_start(const String &q) {
  if (at6_running)
    return false;
  at6_running = true;
  xTaskCreate(at6_run, "ack_timing", 4096, nullptr, 5, &at6_task);
  return true;
}

static void at6_stop() {
  at6_running = false;
}

static void at6_routes() {
  extern WebServer server;
  server.on("/api/ack timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ack timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ack timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ack timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ack timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(at6_running ? 1 : 0) + ",\"count\":" + String(at6_count) +
                    ",\"errors\":" + String(at6_errors) + "}");
  });
}
