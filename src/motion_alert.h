#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// motion_alert: Alert when motion is detected via WiFi sensing
static bool m0890_running = false;
static TaskHandle_t m0890_task = nullptr;
static uint32_t m0890_count = 0;
static uint32_t m0890_errors = 0;

static void m0890_run(void *) {
  m0890_count = 0;
  m0890_errors = 0;
  while (m0890_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0890_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0890_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0890_start(const String &q) {
  if (m0890_running)
    return false;
  m0890_running = true;
  xTaskCreate(m0890_run, "motion_alert", 4096, nullptr, 5, &m0890_task);
  return true;
}

static void m0890_stop() {
  m0890_running = false;
}

static void m0890_routes() {
  extern WebServer server;
  server.on("/api/motion alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("motion alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/motion alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("motion alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/motion alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0890_running ? 1 : 0) + ",\"count\":" +
                    String(m0890_count) + ",\"errors\":" + String(m0890_errors) + "}");
  });
}
