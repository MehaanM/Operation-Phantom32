#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_assoc_quality: Score association quality based on retries and latency
static bool m0678_running = false;
static TaskHandle_t m0678_task = nullptr;
static uint32_t m0678_count = 0;
static uint32_t m0678_errors = 0;

static void m0678_run(void *) {
  m0678_count = 0;
  m0678_errors = 0;
  while (m0678_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0678_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0678_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0678_start(const String &q) {
  if (m0678_running)
    return false;
  m0678_running = true;
  xTaskCreate(m0678_run, "sta_assoc_quality", 4096, nullptr, 5, &m0678_task);
  return true;
}

static void m0678_stop() {
  m0678_running = false;
}

static void m0678_routes() {
  extern WebServer server;
  server.on("/api/sta assoc quality/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta assoc quality", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta assoc quality/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta assoc quality");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta assoc quality/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0678_running ? 1 : 0) + ",\"count\":" +
                    String(m0678_count) + ",\"errors\":" + String(m0678_errors) + "}");
  });
}
