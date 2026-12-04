#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_gap_inject: Inject frames with sequence number gaps
static bool m0758_running = false;
static TaskHandle_t m0758_task = nullptr;
static uint32_t m0758_count = 0;
static uint32_t m0758_errors = 0;

static void m0758_run(void *) {
  m0758_count = 0;
  m0758_errors = 0;
  while (m0758_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0758_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0758_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0758_start(const String &q) {
  if (m0758_running)
    return false;
  m0758_running = true;
  xTaskCreate(m0758_run, "frame_gap_inject", 4096, nullptr, 5, &m0758_task);
  return true;
}

static void m0758_stop() {
  m0758_running = false;
}

static void m0758_routes() {
  extern WebServer server;
  server.on("/api/frame gap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame gap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame gap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame gap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame gap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0758_running ? 1 : 0) + ",\"count\":" +
                    String(m0758_count) + ",\"errors\":" + String(m0758_errors) + "}");
  });
}
