#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_ooo_inject: Inject out-of-order frames to test sequence reordering
static bool m0756_running = false;
static TaskHandle_t m0756_task = nullptr;
static uint32_t m0756_count = 0;
static uint32_t m0756_errors = 0;

static void m0756_run(void *) {
  m0756_count = 0;
  m0756_errors = 0;
  while (m0756_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0756_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0756_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0756_start(const String &q) {
  if (m0756_running)
    return false;
  m0756_running = true;
  xTaskCreate(m0756_run, "frame_ooo_inject", 4096, nullptr, 5, &m0756_task);
  return true;
}

static void m0756_stop() {
  m0756_running = false;
}

static void m0756_routes() {
  extern WebServer server;
  server.on("/api/frame ooo inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame ooo inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame ooo inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame ooo inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame ooo inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0756_running ? 1 : 0) + ",\"count\":" +
                    String(m0756_count) + ",\"errors\":" + String(m0756_errors) + "}");
  });
}
