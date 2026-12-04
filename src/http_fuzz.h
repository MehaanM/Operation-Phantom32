#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// http_fuzz: Fuzz HTTP response handling in clients
static bool m0776_running = false;
static TaskHandle_t m0776_task = nullptr;
static uint32_t m0776_count = 0;
static uint32_t m0776_errors = 0;

static void m0776_run(void *) {
  m0776_count = 0;
  m0776_errors = 0;
  while (m0776_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0776_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0776_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0776_start(const String &q) {
  if (m0776_running)
    return false;
  m0776_running = true;
  xTaskCreate(m0776_run, "http_fuzz", 4096, nullptr, 5, &m0776_task);
  return true;
}

static void m0776_stop() {
  m0776_running = false;
}

static void m0776_routes() {
  extern WebServer server;
  server.on("/api/http fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("http fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/http fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("http fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/http fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0776_running ? 1 : 0) + ",\"count\":" +
                    String(m0776_count) + ",\"errors\":" + String(m0776_errors) + "}");
  });
}
