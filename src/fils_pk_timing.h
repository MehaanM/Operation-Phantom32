#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fils_pk_timing: Time FILS Public Key auth to identify AP implementation
static bool m0814_running = false;
static TaskHandle_t m0814_task = nullptr;
static uint32_t m0814_count = 0;
static uint32_t m0814_errors = 0;

static void m0814_run(void *) {
  m0814_count = 0;
  m0814_errors = 0;
  while (m0814_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0814_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0814_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0814_start(const String &q) {
  if (m0814_running)
    return false;
  m0814_running = true;
  xTaskCreate(m0814_run, "fils_pk_timing", 4096, nullptr, 5, &m0814_task);
  return true;
}

static void m0814_stop() {
  m0814_running = false;
}

static void m0814_routes() {
  extern WebServer server;
  server.on("/api/fils pk timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fils pk timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fils pk timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fils pk timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils pk timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0814_running ? 1 : 0) + ",\"count\":" +
                    String(m0814_count) + ",\"errors\":" + String(m0814_errors) + "}");
  });
}
