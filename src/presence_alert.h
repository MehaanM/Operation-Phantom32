#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// presence_alert: Alert when presence is detected via WiFi sensing
static bool m0891_running = false;
static TaskHandle_t m0891_task = nullptr;
static uint32_t m0891_count = 0;
static uint32_t m0891_errors = 0;

static void m0891_run(void *) {
  m0891_count = 0;
  m0891_errors = 0;
  while (m0891_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0891_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0891_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0891_start(const String &q) {
  if (m0891_running)
    return false;
  m0891_running = true;
  xTaskCreate(m0891_run, "presence_alert", 4096, nullptr, 5, &m0891_task);
  return true;
}

static void m0891_stop() {
  m0891_running = false;
}

static void m0891_routes() {
  extern WebServer server;
  server.on("/api/presence alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("presence alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/presence alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("presence alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/presence alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0891_running ? 1 : 0) + ",\"count\":" +
                    String(m0891_count) + ",\"errors\":" + String(m0891_errors) + "}");
  });
}
