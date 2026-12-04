#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pos_terminal_detect: Detect POS terminal devices from WiFi signatures
static bool m0799_running = false;
static TaskHandle_t m0799_task = nullptr;
static uint32_t m0799_count = 0;
static uint32_t m0799_errors = 0;

static void m0799_run(void *) {
  m0799_count = 0;
  m0799_errors = 0;
  while (m0799_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0799_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0799_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0799_start(const String &q) {
  if (m0799_running)
    return false;
  m0799_running = true;
  xTaskCreate(m0799_run, "pos_terminal_detect", 4096, nullptr, 5, &m0799_task);
  return true;
}

static void m0799_stop() {
  m0799_running = false;
}

static void m0799_routes() {
  extern WebServer server;
  server.on("/api/pos terminal detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pos terminal detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pos terminal detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pos terminal detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pos terminal detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0799_running ? 1 : 0) + ",\"count\":" +
                    String(m0799_count) + ",\"errors\":" + String(m0799_errors) + "}");
  });
}
