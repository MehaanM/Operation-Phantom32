#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// topology_critical_path: Identify critical paths in the wireless mesh topology
static bool m0736_running = false;
static TaskHandle_t m0736_task = nullptr;
static uint32_t m0736_count = 0;
static uint32_t m0736_errors = 0;

static void m0736_run(void *) {
  m0736_count = 0;
  m0736_errors = 0;
  while (m0736_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0736_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0736_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0736_start(const String &q) {
  if (m0736_running)
    return false;
  m0736_running = true;
  xTaskCreate(m0736_run, "topology_critical_path", 4096, nullptr, 5, &m0736_task);
  return true;
}

static void m0736_stop() {
  m0736_running = false;
}

static void m0736_routes() {
  extern WebServer server;
  server.on("/api/topology critical path/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("topology critical path", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/topology critical path/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("topology critical path");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/topology critical path/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0736_running ? 1 : 0) + ",\"count\":" +
                    String(m0736_count) + ",\"errors\":" + String(m0736_errors) + "}");
  });
}
