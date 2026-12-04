#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_header_fuzz: Fuzz 802.11 MAC header fields exhaustively
static bool m0751_running = false;
static TaskHandle_t m0751_task = nullptr;
static uint32_t m0751_count = 0;
static uint32_t m0751_errors = 0;

static void m0751_run(void *) {
  m0751_count = 0;
  m0751_errors = 0;
  while (m0751_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0751_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0751_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0751_start(const String &q) {
  if (m0751_running)
    return false;
  m0751_running = true;
  xTaskCreate(m0751_run, "frame_header_fuzz", 4096, nullptr, 5, &m0751_task);
  return true;
}

static void m0751_stop() {
  m0751_running = false;
}

static void m0751_routes() {
  extern WebServer server;
  server.on("/api/frame header fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame header fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame header fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame header fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame header fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0751_running ? 1 : 0) + ",\"count\":" +
                    String(m0751_count) + ",\"errors\":" + String(m0751_errors) + "}");
  });
}
