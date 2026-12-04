#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_ie_fuzz: Fuzz information element content and lengths
static bool m0753_running = false;
static TaskHandle_t m0753_task = nullptr;
static uint32_t m0753_count = 0;
static uint32_t m0753_errors = 0;

static void m0753_run(void *) {
  m0753_count = 0;
  m0753_errors = 0;
  while (m0753_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0753_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0753_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0753_start(const String &q) {
  if (m0753_running)
    return false;
  m0753_running = true;
  xTaskCreate(m0753_run, "frame_ie_fuzz", 4096, nullptr, 5, &m0753_task);
  return true;
}

static void m0753_stop() {
  m0753_running = false;
}

static void m0753_routes() {
  extern WebServer server;
  server.on("/api/frame ie fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame ie fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame ie fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame ie fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame ie fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0753_running ? 1 : 0) + ",\"count\":" +
                    String(m0753_count) + ",\"errors\":" + String(m0753_errors) + "}");
  });
}
