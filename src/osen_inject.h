#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// osen_inject: Inject OSEN (Hotspot 2.0 security) credential frames
static bool m0812_running = false;
static TaskHandle_t m0812_task = nullptr;
static uint32_t m0812_count = 0;
static uint32_t m0812_errors = 0;

static void m0812_run(void *) {
  m0812_count = 0;
  m0812_errors = 0;
  while (m0812_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0812_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0812_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0812_start(const String &q) {
  if (m0812_running)
    return false;
  m0812_running = true;
  xTaskCreate(m0812_run, "osen_inject", 4096, nullptr, 5, &m0812_task);
  return true;
}

static void m0812_stop() {
  m0812_running = false;
}

static void m0812_routes() {
  extern WebServer server;
  server.on("/api/osen inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("osen inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/osen inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("osen inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/osen inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0812_running ? 1 : 0) + ",\"count\":" +
                    String(m0812_count) + ",\"errors\":" + String(m0812_errors) + "}");
  });
}
