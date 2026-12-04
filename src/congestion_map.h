#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// congestion_map: Map channel congestion across the deployment
static bool m0899_running = false;
static TaskHandle_t m0899_task = nullptr;
static uint32_t m0899_count = 0;
static uint32_t m0899_errors = 0;

static void m0899_run(void *) {
  m0899_count = 0;
  m0899_errors = 0;
  while (m0899_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0899_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0899_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0899_start(const String &q) {
  if (m0899_running)
    return false;
  m0899_running = true;
  xTaskCreate(m0899_run, "congestion_map", 4096, nullptr, 5, &m0899_task);
  return true;
}

static void m0899_stop() {
  m0899_running = false;
}

static void m0899_routes() {
  extern WebServer server;
  server.on("/api/congestion map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("congestion map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/congestion map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("congestion map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/congestion map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0899_running ? 1 : 0) + ",\"count\":" +
                    String(m0899_count) + ",\"errors\":" + String(m0899_errors) + "}");
  });
}
