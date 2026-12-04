#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rate_distribution: Data rate distribution histogram per link
static bool m0903_running = false;
static TaskHandle_t m0903_task = nullptr;
static uint32_t m0903_count = 0;
static uint32_t m0903_errors = 0;

static void m0903_run(void *) {
  m0903_count = 0;
  m0903_errors = 0;
  while (m0903_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0903_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0903_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0903_start(const String &q) {
  if (m0903_running)
    return false;
  m0903_running = true;
  xTaskCreate(m0903_run, "rate_distribution", 4096, nullptr, 5, &m0903_task);
  return true;
}

static void m0903_stop() {
  m0903_running = false;
}

static void m0903_routes() {
  extern WebServer server;
  server.on("/api/rate distribution/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rate distribution", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rate distribution/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rate distribution");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rate distribution/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0903_running ? 1 : 0) + ",\"count\":" +
                    String(m0903_count) + ",\"errors\":" + String(m0903_errors) + "}");
  });
}
