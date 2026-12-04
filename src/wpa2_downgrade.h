#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa2_downgrade: Attempt WPA3 to WPA2 downgrade attack
static bool m0723_running = false;
static TaskHandle_t m0723_task = nullptr;
static uint32_t m0723_count = 0;
static uint32_t m0723_errors = 0;

static void m0723_run(void *) {
  m0723_count = 0;
  m0723_errors = 0;
  while (m0723_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0723_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0723_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0723_start(const String &q) {
  if (m0723_running)
    return false;
  m0723_running = true;
  xTaskCreate(m0723_run, "wpa2_downgrade", 4096, nullptr, 5, &m0723_task);
  return true;
}

static void m0723_stop() {
  m0723_running = false;
}

static void m0723_routes() {
  extern WebServer server;
  server.on("/api/wpa2 downgrade/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa2 downgrade", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa2 downgrade/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa2 downgrade");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa2 downgrade/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0723_running ? 1 : 0) + ",\"count\":" +
                    String(m0723_count) + ",\"errors\":" + String(m0723_errors) + "}");
  });
}
