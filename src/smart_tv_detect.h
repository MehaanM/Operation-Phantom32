#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// smart_tv_detect: Detect smart TVs from probe history and OUI
static bool m0792_running = false;
static TaskHandle_t m0792_task = nullptr;
static uint32_t m0792_count = 0;
static uint32_t m0792_errors = 0;

static void m0792_run(void *) {
  m0792_count = 0;
  m0792_errors = 0;
  while (m0792_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0792_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0792_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0792_start(const String &q) {
  if (m0792_running)
    return false;
  m0792_running = true;
  xTaskCreate(m0792_run, "smart_tv_detect", 4096, nullptr, 5, &m0792_task);
  return true;
}

static void m0792_stop() {
  m0792_running = false;
}

static void m0792_routes() {
  extern WebServer server;
  server.on("/api/smart tv detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("smart tv detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/smart tv detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("smart tv detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/smart tv detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0792_running ? 1 : 0) + ",\"count\":" +
                    String(m0792_count) + ",\"errors\":" + String(m0792_errors) + "}");
  });
}
