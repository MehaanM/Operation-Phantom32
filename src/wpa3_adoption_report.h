#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa3_adoption_report: Report on WPA3 adoption across observed networks
static bool m0923_running = false;
static TaskHandle_t m0923_task = nullptr;
static uint32_t m0923_count = 0;
static uint32_t m0923_errors = 0;

static void m0923_run(void *) {
  m0923_count = 0;
  m0923_errors = 0;
  while (m0923_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0923_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0923_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0923_start(const String &q) {
  if (m0923_running)
    return false;
  m0923_running = true;
  xTaskCreate(m0923_run, "wpa3_adoption_report", 4096, nullptr, 5, &m0923_task);
  return true;
}

static void m0923_stop() {
  m0923_running = false;
}

static void m0923_routes() {
  extern WebServer server;
  server.on("/api/wpa3 adoption report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa3 adoption report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa3 adoption report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa3 adoption report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa3 adoption report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0923_running ? 1 : 0) + ",\"count\":" +
                    String(m0923_count) + ",\"errors\":" + String(m0923_errors) + "}");
  });
}
