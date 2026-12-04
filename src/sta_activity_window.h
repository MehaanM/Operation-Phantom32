#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_activity_window: Track station activity within a sliding time window
static bool m0687_running = false;
static TaskHandle_t m0687_task = nullptr;
static uint32_t m0687_count = 0;
static uint32_t m0687_errors = 0;

static void m0687_run(void *) {
  m0687_count = 0;
  m0687_errors = 0;
  while (m0687_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0687_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0687_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0687_start(const String &q) {
  if (m0687_running)
    return false;
  m0687_running = true;
  xTaskCreate(m0687_run, "sta_activity_window", 4096, nullptr, 5, &m0687_task);
  return true;
}

static void m0687_stop() {
  m0687_running = false;
}

static void m0687_routes() {
  extern WebServer server;
  server.on("/api/sta activity window/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta activity window", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta activity window/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta activity window");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta activity window/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0687_running ? 1 : 0) + ",\"count\":" +
                    String(m0687_count) + ",\"errors\":" + String(m0687_errors) + "}");
  });
}
