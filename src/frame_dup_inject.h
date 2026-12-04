#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_dup_inject: Inject duplicate frames to test deduplication logic
static bool m0757_running = false;
static TaskHandle_t m0757_task = nullptr;
static uint32_t m0757_count = 0;
static uint32_t m0757_errors = 0;

static void m0757_run(void *) {
  m0757_count = 0;
  m0757_errors = 0;
  while (m0757_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0757_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0757_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0757_start(const String &q) {
  if (m0757_running)
    return false;
  m0757_running = true;
  xTaskCreate(m0757_run, "frame_dup_inject", 4096, nullptr, 5, &m0757_task);
  return true;
}

static void m0757_stop() {
  m0757_running = false;
}

static void m0757_routes() {
  extern WebServer server;
  server.on("/api/frame dup inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame dup inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame dup inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame dup inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame dup inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0757_running ? 1 : 0) + ",\"count\":" +
                    String(m0757_count) + ",\"errors\":" + String(m0757_errors) + "}");
  });
}
