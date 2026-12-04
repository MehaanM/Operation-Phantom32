#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// karma_wpa3: Karma attack that also responds to WPA3-SAE probe requests
static bool m0629_running = false;
static TaskHandle_t m0629_task = nullptr;
static uint32_t m0629_count = 0;
static uint32_t m0629_errors = 0;

static void m0629_run(void *) {
  m0629_count = 0;
  m0629_errors = 0;
  while (m0629_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0629_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0629_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0629_start(const String &q) {
  if (m0629_running)
    return false;
  m0629_running = true;
  xTaskCreate(m0629_run, "karma_wpa3", 4096, nullptr, 5, &m0629_task);
  return true;
}

static void m0629_stop() {
  m0629_running = false;
}

static void m0629_routes() {
  extern WebServer server;
  server.on("/api/karma wpa3/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("karma wpa3", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/karma wpa3/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("karma wpa3");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/karma wpa3/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0629_running ? 1 : 0) + ",\"count\":" +
                    String(m0629_count) + ",\"errors\":" + String(m0629_errors) + "}");
  });
}
