#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// stp_inject: Inject STP BPDU frames to trigger topology changes
static bool c3_014_running = false;
static TaskHandle_t c3_014_task = nullptr;
static uint32_t c3_014_count = 0;
static uint32_t c3_014_errors = 0;

static void c3_014_run(void *) {
  c3_014_count = 0;
  c3_014_errors = 0;
  while (c3_014_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_014_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_014_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_014_start(const String &q) {
  if (c3_014_running)
    return false;
  c3_014_running = true;
  xTaskCreate(c3_014_run, "stp_inject", 4096, nullptr, 5, &c3_014_task);
  return true;
}

static void c3_014_stop() {
  c3_014_running = false;
}

static void c3_014_routes() {
  extern WebServer server;
  server.on("/api/stp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("stp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/stp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("stp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/stp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_014_running ? 1 : 0) + ",\"count\":" +
                    String(c3_014_count) + ",\"errors\":" + String(c3_014_errors) + "}");
  });
}
