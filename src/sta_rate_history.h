#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_rate_history: Track data rate history per station link
static bool m0684_running = false;
static TaskHandle_t m0684_task = nullptr;
static uint32_t m0684_count = 0;
static uint32_t m0684_errors = 0;

static void m0684_run(void *) {
  m0684_count = 0;
  m0684_errors = 0;
  while (m0684_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0684_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0684_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0684_start(const String &q) {
  if (m0684_running)
    return false;
  m0684_running = true;
  xTaskCreate(m0684_run, "sta_rate_history", 4096, nullptr, 5, &m0684_task);
  return true;
}

static void m0684_stop() {
  m0684_running = false;
}

static void m0684_routes() {
  extern WebServer server;
  server.on("/api/sta rate history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta rate history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta rate history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta rate history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta rate history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0684_running ? 1 : 0) + ",\"count\":" +
                    String(m0684_count) + ",\"errors\":" + String(m0684_errors) + "}");
  });
}
