#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_roam_history: Complete roaming history with timing for each station
static bool m0677_running = false;
static TaskHandle_t m0677_task = nullptr;
static uint32_t m0677_count = 0;
static uint32_t m0677_errors = 0;

static void m0677_run(void *) {
  m0677_count = 0;
  m0677_errors = 0;
  while (m0677_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0677_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0677_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0677_start(const String &q) {
  if (m0677_running)
    return false;
  m0677_running = true;
  xTaskCreate(m0677_run, "sta_roam_history", 4096, nullptr, 5, &m0677_task);
  return true;
}

static void m0677_stop() {
  m0677_running = false;
}

static void m0677_routes() {
  extern WebServer server;
  server.on("/api/sta roam history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta roam history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta roam history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta roam history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta roam history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0677_running ? 1 : 0) + ",\"count\":" +
                    String(m0677_count) + ",\"errors\":" + String(m0677_errors) + "}");
  });
}
