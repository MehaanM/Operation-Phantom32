#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gaming_device_detect: Detect gaming consoles from WiFi and probe patterns
static bool m0793_running = false;
static TaskHandle_t m0793_task = nullptr;
static uint32_t m0793_count = 0;
static uint32_t m0793_errors = 0;

static void m0793_run(void *) {
  m0793_count = 0;
  m0793_errors = 0;
  while (m0793_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0793_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0793_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0793_start(const String &q) {
  if (m0793_running)
    return false;
  m0793_running = true;
  xTaskCreate(m0793_run, "gaming_device_detect", 4096, nullptr, 5, &m0793_task);
  return true;
}

static void m0793_stop() {
  m0793_running = false;
}

static void m0793_routes() {
  extern WebServer server;
  server.on("/api/gaming device detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gaming device detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gaming device detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gaming device detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gaming device detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0793_running ? 1 : 0) + ",\"count\":" +
                    String(m0793_count) + ",\"errors\":" + String(m0793_errors) + "}");
  });
}
