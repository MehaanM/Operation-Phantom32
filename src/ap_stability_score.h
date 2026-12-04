#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_stability_score: Score AP stability based on beacon interval consistency
static bool m0704_running = false;
static TaskHandle_t m0704_task = nullptr;
static uint32_t m0704_count = 0;
static uint32_t m0704_errors = 0;

static void m0704_run(void *) {
  m0704_count = 0;
  m0704_errors = 0;
  while (m0704_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0704_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0704_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0704_start(const String &q) {
  if (m0704_running)
    return false;
  m0704_running = true;
  xTaskCreate(m0704_run, "ap_stability_score", 4096, nullptr, 5, &m0704_task);
  return true;
}

static void m0704_stop() {
  m0704_running = false;
}

static void m0704_routes() {
  extern WebServer server;
  server.on("/api/ap stability score/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap stability score", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap stability score/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap stability score");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap stability score/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0704_running ? 1 : 0) + ",\"count\":" +
                    String(m0704_count) + ",\"errors\":" + String(m0704_errors) + "}");
  });
}
