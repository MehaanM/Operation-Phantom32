#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// steer_trigger: Trigger BSS steering for a target client to a specified AP
static bool st1_running = false;
static TaskHandle_t st1_task = nullptr;
static uint32_t st1_count = 0;
static uint32_t st1_errors = 0;

static void st1_run(void *) {
  st1_count = 0;
  st1_errors = 0;
  while (st1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    st1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  st1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool st1_start(const String &q) {
  if (st1_running)
    return false;
  st1_running = true;
  xTaskCreate(st1_run, "steer_trigger", 4096, nullptr, 5, &st1_task);
  return true;
}

static void st1_stop() {
  st1_running = false;
}

static void st1_routes() {
  extern WebServer server;
  server.on("/api/steer trigger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("steer trigger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/steer trigger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("steer trigger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/steer trigger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(st1_running ? 1 : 0) + ",\"count\":" + String(st1_count) +
                    ",\"errors\":" + String(st1_errors) + "}");
  });
}
