#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_timing: Time WPS M1-M8 exchange to infer PIN validation
static bool m0710_running = false;
static TaskHandle_t m0710_task = nullptr;
static uint32_t m0710_count = 0;
static uint32_t m0710_errors = 0;

static void m0710_run(void *) {
  m0710_count = 0;
  m0710_errors = 0;
  while (m0710_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0710_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0710_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0710_start(const String &q) {
  if (m0710_running)
    return false;
  m0710_running = true;
  xTaskCreate(m0710_run, "wps_timing", 4096, nullptr, 5, &m0710_task);
  return true;
}

static void m0710_stop() {
  m0710_running = false;
}

static void m0710_routes() {
  extern WebServer server;
  server.on("/api/wps timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0710_running ? 1 : 0) + ",\"count\":" +
                    String(m0710_count) + ",\"errors\":" + String(m0710_errors) + "}");
  });
}
