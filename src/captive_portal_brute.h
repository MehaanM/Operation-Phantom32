#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// captive_portal_brute: Brute-force captive portal authentication
static bool m0802_running = false;
static TaskHandle_t m0802_task = nullptr;
static uint32_t m0802_count = 0;
static uint32_t m0802_errors = 0;

static void m0802_run(void *) {
  m0802_count = 0;
  m0802_errors = 0;
  while (m0802_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0802_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0802_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0802_start(const String &q) {
  if (m0802_running)
    return false;
  m0802_running = true;
  xTaskCreate(m0802_run, "captive_portal_brute", 4096, nullptr, 5, &m0802_task);
  return true;
}

static void m0802_stop() {
  m0802_running = false;
}

static void m0802_routes() {
  extern WebServer server;
  server.on("/api/captive portal brute/start", HTTP_POST, []() {
    bool ok = tool_start("captive portal brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/captive portal brute/stop", HTTP_POST, []() {
    tool_stop("captive portal brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/captive portal brute/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0802_running ? 1 : 0) + ",\"count\":" +
                    String(m0802_count) + ",\"errors\":" + String(m0802_errors) + "}");
  });
}
