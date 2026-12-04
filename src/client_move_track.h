#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// client_move_track: Track clients moving between APs in a topology
static bool m0739_running = false;
static TaskHandle_t m0739_task = nullptr;
static uint32_t m0739_count = 0;
static uint32_t m0739_errors = 0;

static void m0739_run(void *) {
  m0739_count = 0;
  m0739_errors = 0;
  while (m0739_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0739_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0739_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0739_start(const String &q) {
  if (m0739_running)
    return false;
  m0739_running = true;
  xTaskCreate(m0739_run, "client_move_track", 4096, nullptr, 5, &m0739_task);
  return true;
}

static void m0739_stop() {
  m0739_running = false;
}

static void m0739_routes() {
  extern WebServer server;
  server.on("/api/client move track/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("client move track", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/client move track/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("client move track");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/client move track/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0739_running ? 1 : 0) + ",\"count\":" +
                    String(m0739_count) + ",\"errors\":" + String(m0739_errors) + "}");
  });
}
