#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_replay: Replay captured Z-Wave frame sequences
static bool m0865_running = false;
static TaskHandle_t m0865_task = nullptr;
static uint32_t m0865_count = 0;
static uint32_t m0865_errors = 0;

static void m0865_run(void *) {
  m0865_count = 0;
  m0865_errors = 0;
  while (m0865_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0865_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0865_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0865_start(const String &q) {
  if (m0865_running)
    return false;
  m0865_running = true;
  xTaskCreate(m0865_run, "zwave_replay", 4096, nullptr, 5, &m0865_task);
  return true;
}

static void m0865_stop() {
  m0865_running = false;
}

static void m0865_routes() {
  extern WebServer server;
  server.on("/api/zwave replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0865_running ? 1 : 0) + ",\"count\":" +
                    String(m0865_count) + ",\"errors\":" + String(m0865_errors) + "}");
  });
}
