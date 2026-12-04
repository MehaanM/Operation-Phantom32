#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_wep: Legacy WEP evil twin for compatibility testing
static bool m0627_running = false;
static TaskHandle_t m0627_task = nullptr;
static uint32_t m0627_count = 0;
static uint32_t m0627_errors = 0;

static void m0627_run(void *) {
  m0627_count = 0;
  m0627_errors = 0;
  while (m0627_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0627_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0627_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0627_start(const String &q) {
  if (m0627_running)
    return false;
  m0627_running = true;
  xTaskCreate(m0627_run, "evil_twin_wep", 4096, nullptr, 5, &m0627_task);
  return true;
}

static void m0627_stop() {
  m0627_running = false;
}

static void m0627_routes() {
  extern WebServer server;
  server.on("/api/evil twin wep/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin wep", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin wep/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin wep");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin wep/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0627_running ? 1 : 0) + ",\"count\":" +
                    String(m0627_count) + ",\"errors\":" + String(m0627_errors) + "}");
  });
}
