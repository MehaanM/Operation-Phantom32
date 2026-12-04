#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mac_auth_bypass: Bypass MAC-based authentication by cloning a known device
static bool m0804_running = false;
static TaskHandle_t m0804_task = nullptr;
static uint32_t m0804_count = 0;
static uint32_t m0804_errors = 0;

static void m0804_run(void *) {
  m0804_count = 0;
  m0804_errors = 0;
  while (m0804_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0804_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0804_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0804_start(const String &q) {
  if (m0804_running)
    return false;
  m0804_running = true;
  xTaskCreate(m0804_run, "mac_auth_bypass", 4096, nullptr, 5, &m0804_task);
  return true;
}

static void m0804_stop() {
  m0804_running = false;
}

static void m0804_routes() {
  extern WebServer server;
  server.on("/api/mac auth bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mac auth bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mac auth bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mac auth bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mac auth bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0804_running ? 1 : 0) + ",\"count\":" +
                    String(m0804_count) + ",\"errors\":" + String(m0804_errors) + "}");
  });
}
