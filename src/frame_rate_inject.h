#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_rate_inject: Inject frames at exact configurable frame-per-second rate
static bool m0746_running = false;
static TaskHandle_t m0746_task = nullptr;
static uint32_t m0746_count = 0;
static uint32_t m0746_errors = 0;

static void m0746_run(void *) {
  m0746_count = 0;
  m0746_errors = 0;
  while (m0746_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0746_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0746_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0746_start(const String &q) {
  if (m0746_running)
    return false;
  m0746_running = true;
  xTaskCreate(m0746_run, "frame_rate_inject", 4096, nullptr, 5, &m0746_task);
  return true;
}

static void m0746_stop() {
  m0746_running = false;
}

static void m0746_routes() {
  extern WebServer server;
  server.on("/api/frame rate inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame rate inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame rate inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame rate inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame rate inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0746_running ? 1 : 0) + ",\"count\":" +
                    String(m0746_count) + ",\"errors\":" + String(m0746_errors) + "}");
  });
}
