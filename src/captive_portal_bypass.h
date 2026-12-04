#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// captive_portal_bypass: Bypass captive portal via MAC cloning of an authenticated host
static bool m0803_running = false;
static TaskHandle_t m0803_task = nullptr;
static uint32_t m0803_count = 0;
static uint32_t m0803_errors = 0;

static void m0803_run(void *) {
  m0803_count = 0;
  m0803_errors = 0;
  while (m0803_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0803_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0803_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0803_start(const String &q) {
  if (m0803_running)
    return false;
  m0803_running = true;
  xTaskCreate(m0803_run, "captive_portal_bypass", 4096, nullptr, 5, &m0803_task);
  return true;
}

static void m0803_stop() {
  m0803_running = false;
}

static void m0803_routes() {
  extern WebServer server;
  server.on("/api/captive portal bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("captive portal bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/captive portal bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("captive portal bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/captive portal bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0803_running ? 1 : 0) + ",\"count\":" +
                    String(m0803_count) + ",\"errors\":" + String(m0803_errors) + "}");
  });
}
