#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa_migration_attack: Attack WPA2/WPA3 mixed mode to downgrade to WPA2
static bool m0805_running = false;
static TaskHandle_t m0805_task = nullptr;
static uint32_t m0805_count = 0;
static uint32_t m0805_errors = 0;

static void m0805_run(void *) {
  m0805_count = 0;
  m0805_errors = 0;
  while (m0805_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0805_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0805_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0805_start(const String &q) {
  if (m0805_running)
    return false;
  m0805_running = true;
  xTaskCreate(m0805_run, "wpa_migration_attack", 4096, nullptr, 5, &m0805_task);
  return true;
}

static void m0805_stop() {
  m0805_running = false;
}

static void m0805_routes() {
  extern WebServer server;
  server.on("/api/wpa migration attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa migration attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa migration attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa migration attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa migration attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0805_running ? 1 : 0) + ",\"count\":" +
                    String(m0805_count) + ",\"errors\":" + String(m0805_errors) + "}");
  });
}
