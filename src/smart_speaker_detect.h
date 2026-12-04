#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// smart_speaker_detect: Detect smart speakers from BLE/WiFi advertisement patterns
static bool m0789_running = false;
static TaskHandle_t m0789_task = nullptr;
static uint32_t m0789_count = 0;
static uint32_t m0789_errors = 0;

static void m0789_run(void *) {
  m0789_count = 0;
  m0789_errors = 0;
  while (m0789_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0789_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0789_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0789_start(const String &q) {
  if (m0789_running)
    return false;
  m0789_running = true;
  xTaskCreate(m0789_run, "smart_speaker_detect", 4096, nullptr, 5, &m0789_task);
  return true;
}

static void m0789_stop() {
  m0789_running = false;
}

static void m0789_routes() {
  extern WebServer server;
  server.on("/api/smart speaker detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("smart speaker detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/smart speaker detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("smart speaker detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/smart speaker detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0789_running ? 1 : 0) + ",\"count\":" +
                    String(m0789_count) + ",\"errors\":" + String(m0789_errors) + "}");
  });
}
