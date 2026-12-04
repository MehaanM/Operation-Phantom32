#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// topology_export: Export network topology in DOT/GraphML format
static bool m0734_running = false;
static TaskHandle_t m0734_task = nullptr;
static uint32_t m0734_count = 0;
static uint32_t m0734_errors = 0;

static void m0734_run(void *) {
  m0734_count = 0;
  m0734_errors = 0;
  while (m0734_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0734_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0734_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0734_start(const String &q) {
  if (m0734_running)
    return false;
  m0734_running = true;
  xTaskCreate(m0734_run, "topology_export", 4096, nullptr, 5, &m0734_task);
  return true;
}

static void m0734_stop() {
  m0734_running = false;
}

static void m0734_routes() {
  extern WebServer server;
  server.on("/api/topology export/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("topology export", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/topology export/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("topology export");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/topology export/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0734_running ? 1 : 0) + ",\"count\":" +
                    String(m0734_count) + ",\"errors\":" + String(m0734_errors) + "}");
  });
}
