#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa2_enterprise_brute: Brute-force WPA2 Enterprise credentials over PEAP
static bool m0800_running = false;
static TaskHandle_t m0800_task = nullptr;
static uint32_t m0800_count = 0;
static uint32_t m0800_errors = 0;

static void m0800_run(void *) {
  m0800_count = 0;
  m0800_errors = 0;
  while (m0800_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0800_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0800_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0800_start(const String &q) {
  if (m0800_running)
    return false;
  m0800_running = true;
  xTaskCreate(m0800_run, "wpa2_enterprise_brute", 4096, nullptr, 5, &m0800_task);
  return true;
}

static void m0800_stop() {
  m0800_running = false;
}

static void m0800_routes() {
  extern WebServer server;
  server.on("/api/wpa2 enterprise brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa2 enterprise brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa2 enterprise brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa2 enterprise brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa2 enterprise brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0800_running ? 1 : 0) + ",\"count\":" +
                    String(m0800_count) + ",\"errors\":" + String(m0800_errors) + "}");
  });
}
