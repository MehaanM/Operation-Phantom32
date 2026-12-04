#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_classify: Classify handshake type: 4-way, group, FT, SAE
static bool m0721_running = false;
static TaskHandle_t m0721_task = nullptr;
static uint32_t m0721_count = 0;
static uint32_t m0721_errors = 0;

static void m0721_run(void *) {
  m0721_count = 0;
  m0721_errors = 0;
  while (m0721_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0721_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0721_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0721_start(const String &q) {
  if (m0721_running)
    return false;
  m0721_running = true;
  xTaskCreate(m0721_run, "handshake_classify", 4096, nullptr, 5, &m0721_task);
  return true;
}

static void m0721_stop() {
  m0721_running = false;
}

static void m0721_routes() {
  extern WebServer server;
  server.on("/api/handshake classify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake classify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake classify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake classify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake classify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0721_running ? 1 : 0) + ",\"count\":" +
                    String(m0721_count) + ",\"errors\":" + String(m0721_errors) + "}");
  });
}
