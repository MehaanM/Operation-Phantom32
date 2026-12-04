#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// captive_portal_fuzz: Fuzz captive portal HTTP handling
static bool m0777_running = false;
static TaskHandle_t m0777_task = nullptr;
static uint32_t m0777_count = 0;
static uint32_t m0777_errors = 0;

static void m0777_run(void *) {
  m0777_count = 0;
  m0777_errors = 0;
  while (m0777_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0777_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0777_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0777_start(const String &q) {
  if (m0777_running)
    return false;
  m0777_running = true;
  xTaskCreate(m0777_run, "captive_portal_fuzz", 4096, nullptr, 5, &m0777_task);
  return true;
}

static void m0777_stop() {
  m0777_running = false;
}

static void m0777_routes() {
  extern WebServer server;
  server.on("/api/captive portal fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("captive portal fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/captive portal fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("captive portal fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/captive portal fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0777_running ? 1 : 0) + ",\"count\":" +
                    String(m0777_count) + ",\"errors\":" + String(m0777_errors) + "}");
  });
}
