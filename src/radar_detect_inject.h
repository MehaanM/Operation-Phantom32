#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// radar_detect_inject: Inject radar detection report action frames
static bool m0654_running = false;
static TaskHandle_t m0654_task = nullptr;
static uint32_t m0654_count = 0;
static uint32_t m0654_errors = 0;

static void m0654_run(void *) {
  m0654_count = 0;
  m0654_errors = 0;
  while (m0654_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0654_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0654_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0654_start(const String &q) {
  if (m0654_running)
    return false;
  m0654_running = true;
  xTaskCreate(m0654_run, "radar_detect_inject", 4096, nullptr, 5, &m0654_task);
  return true;
}

static void m0654_stop() {
  m0654_running = false;
}

static void m0654_routes() {
  extern WebServer server;
  server.on("/api/radar detect inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("radar detect inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/radar detect inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("radar detect inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/radar detect inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0654_running ? 1 : 0) + ",\"count\":" +
                    String(m0654_count) + ",\"errors\":" + String(m0654_errors) + "}");
  });
}
