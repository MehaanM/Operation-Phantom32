#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// net_map_export: Export network map to JSON/GraphML for offline visualization
static bool m0730_running = false;
static TaskHandle_t m0730_task = nullptr;
static uint32_t m0730_count = 0;
static uint32_t m0730_errors = 0;

static void m0730_run(void *) {
  m0730_count = 0;
  m0730_errors = 0;
  while (m0730_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0730_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0730_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0730_start(const String &q) {
  if (m0730_running)
    return false;
  m0730_running = true;
  xTaskCreate(m0730_run, "net_map_export", 4096, nullptr, 5, &m0730_task);
  return true;
}

static void m0730_stop() {
  m0730_running = false;
}

static void m0730_routes() {
  extern WebServer server;
  server.on("/api/net map export/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("net map export", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/net map export/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("net map export");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/net map export/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0730_running ? 1 : 0) + ",\"count\":" +
                    String(m0730_count) + ",\"errors\":" + String(m0730_errors) + "}");
  });
}
