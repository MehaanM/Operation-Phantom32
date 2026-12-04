#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// chipset_detect: Identify WiFi chipset from regulatory and feature declarations
static bool m0783_running = false;
static TaskHandle_t m0783_task = nullptr;
static uint32_t m0783_count = 0;
static uint32_t m0783_errors = 0;

static void m0783_run(void *) {
  m0783_count = 0;
  m0783_errors = 0;
  while (m0783_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0783_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0783_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0783_start(const String &q) {
  if (m0783_running)
    return false;
  m0783_running = true;
  xTaskCreate(m0783_run, "chipset_detect", 4096, nullptr, 5, &m0783_task);
  return true;
}

static void m0783_stop() {
  m0783_running = false;
}

static void m0783_routes() {
  extern WebServer server;
  server.on("/api/chipset detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("chipset detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/chipset detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("chipset detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/chipset detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0783_running ? 1 : 0) + ",\"count\":" +
                    String(m0783_count) + ",\"errors\":" + String(m0783_errors) + "}");
  });
}
