#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_rollover_inject: Inject sequence number rollover to test counter handling
static bool m0759_running = false;
static TaskHandle_t m0759_task = nullptr;
static uint32_t m0759_count = 0;
static uint32_t m0759_errors = 0;

static void m0759_run(void *) {
  m0759_count = 0;
  m0759_errors = 0;
  while (m0759_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0759_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0759_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0759_start(const String &q) {
  if (m0759_running)
    return false;
  m0759_running = true;
  xTaskCreate(m0759_run, "frame_rollover_inject", 4096, nullptr, 5, &m0759_task);
  return true;
}

static void m0759_stop() {
  m0759_running = false;
}

static void m0759_routes() {
  extern WebServer server;
  server.on("/api/frame rollover inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame rollover inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame rollover inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame rollover inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame rollover inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0759_running ? 1 : 0) + ",\"count\":" +
                    String(m0759_count) + ",\"errors\":" + String(m0759_errors) + "}");
  });
}
