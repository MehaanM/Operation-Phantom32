#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_burst_inject: Inject frames in configurable burst sizes
static bool m0747_running = false;
static TaskHandle_t m0747_task = nullptr;
static uint32_t m0747_count = 0;
static uint32_t m0747_errors = 0;

static void m0747_run(void *) {
  m0747_count = 0;
  m0747_errors = 0;
  while (m0747_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0747_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0747_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0747_start(const String &q) {
  if (m0747_running)
    return false;
  m0747_running = true;
  xTaskCreate(m0747_run, "frame_burst_inject", 4096, nullptr, 5, &m0747_task);
  return true;
}

static void m0747_stop() {
  m0747_running = false;
}

static void m0747_routes() {
  extern WebServer server;
  server.on("/api/frame burst inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame burst inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame burst inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame burst inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame burst inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0747_running ? 1 : 0) + ",\"count\":" +
                    String(m0747_count) + ",\"errors\":" + String(m0747_errors) + "}");
  });
}
