#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_idle_detector: Detect idle stations that have been inactive over threshold
static bool m0688_running = false;
static TaskHandle_t m0688_task = nullptr;
static uint32_t m0688_count = 0;
static uint32_t m0688_errors = 0;

static void m0688_run(void *) {
  m0688_count = 0;
  m0688_errors = 0;
  while (m0688_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0688_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0688_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0688_start(const String &q) {
  if (m0688_running)
    return false;
  m0688_running = true;
  xTaskCreate(m0688_run, "sta_idle_detector", 4096, nullptr, 5, &m0688_task);
  return true;
}

static void m0688_stop() {
  m0688_running = false;
}

static void m0688_routes() {
  extern WebServer server;
  server.on("/api/sta idle detector/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta idle detector", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta idle detector/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta idle detector");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta idle detector/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0688_running ? 1 : 0) + ",\"count\":" +
                    String(m0688_count) + ",\"errors\":" + String(m0688_errors) + "}");
  });
}
