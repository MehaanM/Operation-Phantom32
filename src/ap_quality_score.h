#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_quality_score: Composite quality score for each AP based on many metrics
static bool m0694_running = false;
static TaskHandle_t m0694_task = nullptr;
static uint32_t m0694_count = 0;
static uint32_t m0694_errors = 0;

static void m0694_run(void *) {
  m0694_count = 0;
  m0694_errors = 0;
  while (m0694_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0694_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0694_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0694_start(const String &q) {
  if (m0694_running)
    return false;
  m0694_running = true;
  xTaskCreate(m0694_run, "ap_quality_score", 4096, nullptr, 5, &m0694_task);
  return true;
}

static void m0694_stop() {
  m0694_running = false;
}

static void m0694_routes() {
  extern WebServer server;
  server.on("/api/ap quality score/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap quality score", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap quality score/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap quality score");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap quality score/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0694_running ? 1 : 0) + ",\"count\":" +
                    String(m0694_count) + ",\"errors\":" + String(m0694_errors) + "}");
  });
}
