#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_error_map: Map error rates across all observed APs
static bool m0703_running = false;
static TaskHandle_t m0703_task = nullptr;
static uint32_t m0703_count = 0;
static uint32_t m0703_errors = 0;

static void m0703_run(void *) {
  m0703_count = 0;
  m0703_errors = 0;
  while (m0703_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0703_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0703_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0703_start(const String &q) {
  if (m0703_running)
    return false;
  m0703_running = true;
  xTaskCreate(m0703_run, "ap_error_map", 4096, nullptr, 5, &m0703_task);
  return true;
}

static void m0703_stop() {
  m0703_running = false;
}

static void m0703_routes() {
  extern WebServer server;
  server.on("/api/ap error map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap error map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap error map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap error map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap error map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0703_running ? 1 : 0) + ",\"count\":" +
                    String(m0703_count) + ",\"errors\":" + String(m0703_errors) + "}");
  });
}
