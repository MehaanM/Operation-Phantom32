#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// crash_reporter: Capture and report ESP32 crash dump details
static bool m0949_running = false;
static TaskHandle_t m0949_task = nullptr;
static uint32_t m0949_count = 0;
static uint32_t m0949_errors = 0;

static void m0949_run(void *) {
  m0949_count = 0;
  m0949_errors = 0;
  while (m0949_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0949_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0949_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0949_start(const String &q) {
  if (m0949_running)
    return false;
  m0949_running = true;
  xTaskCreate(m0949_run, "crash_reporter", 4096, nullptr, 5, &m0949_task);
  return true;
}

static void m0949_stop() {
  m0949_running = false;
}

static void m0949_routes() {
  extern WebServer server;
  server.on("/api/crash reporter/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("crash reporter", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/crash reporter/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("crash reporter");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/crash reporter/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0949_running ? 1 : 0) + ",\"count\":" +
                    String(m0949_count) + ",\"errors\":" + String(m0949_errors) + "}");
  });
}
