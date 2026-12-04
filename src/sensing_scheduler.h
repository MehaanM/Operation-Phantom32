#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sensing_scheduler: Schedule WiFi sensing sessions at configurable intervals
static bool m0889_running = false;
static TaskHandle_t m0889_task = nullptr;
static uint32_t m0889_count = 0;
static uint32_t m0889_errors = 0;

static void m0889_run(void *) {
  m0889_count = 0;
  m0889_errors = 0;
  while (m0889_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0889_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0889_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0889_start(const String &q) {
  if (m0889_running)
    return false;
  m0889_running = true;
  xTaskCreate(m0889_run, "sensing_scheduler", 4096, nullptr, 5, &m0889_task);
  return true;
}

static void m0889_stop() {
  m0889_running = false;
}

static void m0889_routes() {
  extern WebServer server;
  server.on("/api/sensing scheduler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sensing scheduler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sensing scheduler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sensing scheduler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sensing scheduler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0889_running ? 1 : 0) + ",\"count\":" +
                    String(m0889_count) + ",\"errors\":" + String(m0889_errors) + "}");
  });
}
