#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// roaming_map: Map client roaming patterns across the topology
static bool m0740_running = false;
static TaskHandle_t m0740_task = nullptr;
static uint32_t m0740_count = 0;
static uint32_t m0740_errors = 0;

static void m0740_run(void *) {
  m0740_count = 0;
  m0740_errors = 0;
  while (m0740_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0740_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0740_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0740_start(const String &q) {
  if (m0740_running)
    return false;
  m0740_running = true;
  xTaskCreate(m0740_run, "roaming_map", 4096, nullptr, 5, &m0740_task);
  return true;
}

static void m0740_stop() {
  m0740_running = false;
}

static void m0740_routes() {
  extern WebServer server;
  server.on("/api/roaming map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("roaming map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/roaming map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("roaming map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/roaming map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0740_running ? 1 : 0) + ",\"count\":" +
                    String(m0740_count) + ",\"errors\":" + String(m0740_errors) + "}");
  });
}
