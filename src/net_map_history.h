#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// net_map_history: Build a history of topology changes over time
static bool m0733_running = false;
static TaskHandle_t m0733_task = nullptr;
static uint32_t m0733_count = 0;
static uint32_t m0733_errors = 0;

static void m0733_run(void *) {
  m0733_count = 0;
  m0733_errors = 0;
  while (m0733_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0733_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0733_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0733_start(const String &q) {
  if (m0733_running)
    return false;
  m0733_running = true;
  xTaskCreate(m0733_run, "net_map_history", 4096, nullptr, 5, &m0733_task);
  return true;
}

static void m0733_stop() {
  m0733_running = false;
}

static void m0733_routes() {
  extern WebServer server;
  server.on("/api/net map history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("net map history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/net map history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("net map history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/net map history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0733_running ? 1 : 0) + ",\"count\":" +
                    String(m0733_count) + ",\"errors\":" + String(m0733_errors) + "}");
  });
}
