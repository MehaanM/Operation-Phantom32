#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beamforming_feedback: Capture explicit beamforming feedback matrices
static bool m0884_running = false;
static TaskHandle_t m0884_task = nullptr;
static uint32_t m0884_count = 0;
static uint32_t m0884_errors = 0;

static void m0884_run(void *) {
  m0884_count = 0;
  m0884_errors = 0;
  while (m0884_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0884_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0884_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0884_start(const String &q) {
  if (m0884_running)
    return false;
  m0884_running = true;
  xTaskCreate(m0884_run, "beamforming_feedback", 4096, nullptr, 5, &m0884_task);
  return true;
}

static void m0884_stop() {
  m0884_running = false;
}

static void m0884_routes() {
  extern WebServer server;
  server.on("/api/beamforming feedback/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beamforming feedback", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beamforming feedback/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beamforming feedback");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beamforming feedback/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0884_running ? 1 : 0) + ",\"count\":" +
                    String(m0884_count) + ",\"errors\":" + String(m0884_errors) + "}");
  });
}
