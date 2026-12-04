#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_wpa2: Evil twin with WPA2 CCMP configuration matching target
static bool m0625_running = false;
static TaskHandle_t m0625_task = nullptr;
static uint32_t m0625_count = 0;
static uint32_t m0625_errors = 0;

static void m0625_run(void *) {
  m0625_count = 0;
  m0625_errors = 0;
  while (m0625_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0625_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0625_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0625_start(const String &q) {
  if (m0625_running)
    return false;
  m0625_running = true;
  xTaskCreate(m0625_run, "evil_twin_wpa2", 4096, nullptr, 5, &m0625_task);
  return true;
}

static void m0625_stop() {
  m0625_running = false;
}

static void m0625_routes() {
  extern WebServer server;
  server.on("/api/evil twin wpa2/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin wpa2", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin wpa2/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin wpa2");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin wpa2/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0625_running ? 1 : 0) + ",\"count\":" +
                    String(m0625_count) + ",\"errors\":" + String(m0625_errors) + "}");
  });
}
