#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_length_fuzz: Test frame handling with under and over-length frames
static bool m0754_running = false;
static TaskHandle_t m0754_task = nullptr;
static uint32_t m0754_count = 0;
static uint32_t m0754_errors = 0;

static void m0754_run(void *) {
  m0754_count = 0;
  m0754_errors = 0;
  while (m0754_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0754_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0754_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0754_start(const String &q) {
  if (m0754_running)
    return false;
  m0754_running = true;
  xTaskCreate(m0754_run, "frame_length_fuzz", 4096, nullptr, 5, &m0754_task);
  return true;
}

static void m0754_stop() {
  m0754_running = false;
}

static void m0754_routes() {
  extern WebServer server;
  server.on("/api/frame length fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame length fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame length fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame length fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame length fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0754_running ? 1 : 0) + ",\"count\":" +
                    String(m0754_count) + ",\"errors\":" + String(m0754_errors) + "}");
  });
}
