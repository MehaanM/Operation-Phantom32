#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ptk_derive: Derive PTK from captured handshake and known PSK
static bool m0718_running = false;
static TaskHandle_t m0718_task = nullptr;
static uint32_t m0718_count = 0;
static uint32_t m0718_errors = 0;

static void m0718_run(void *) {
  m0718_count = 0;
  m0718_errors = 0;
  while (m0718_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0718_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0718_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0718_start(const String &q) {
  if (m0718_running)
    return false;
  m0718_running = true;
  xTaskCreate(m0718_run, "ptk_derive", 4096, nullptr, 5, &m0718_task);
  return true;
}

static void m0718_stop() {
  m0718_running = false;
}

static void m0718_routes() {
  extern WebServer server;
  server.on("/api/ptk derive/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ptk derive", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ptk derive/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ptk derive");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ptk derive/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0718_running ? 1 : 0) + ",\"count\":" +
                    String(m0718_count) + ",\"errors\":" + String(m0718_errors) + "}");
  });
}
