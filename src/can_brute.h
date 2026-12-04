#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// can_brute: Brute-force CAN message IDs for undocumented commands
static bool cb1_running = false;
static TaskHandle_t cb1_task = nullptr;
static uint32_t cb1_count = 0;
static uint32_t cb1_errors = 0;

static void cb1_run(void *) {
  cb1_count = 0;
  cb1_errors = 0;
  while (cb1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cb1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cb1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cb1_start(const String &q) {
  if (cb1_running)
    return false;
  cb1_running = true;
  xTaskCreate(cb1_run, "can_brute", 4096, nullptr, 5, &cb1_task);
  return true;
}

static void cb1_stop() {
  cb1_running = false;
}

static void cb1_routes() {
  extern WebServer server;
  server.on("/api/can brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("can brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/can brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("can brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/can brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cb1_running ? 1 : 0) + ",\"count\":" + String(cb1_count) +
                    ",\"errors\":" + String(cb1_errors) + "}");
  });
}
