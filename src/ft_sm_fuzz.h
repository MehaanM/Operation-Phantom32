#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ft_sm_fuzz: Fuzz the 802.11r Fast Transition state machine
static bool m0764_running = false;
static TaskHandle_t m0764_task = nullptr;
static uint32_t m0764_count = 0;
static uint32_t m0764_errors = 0;

static void m0764_run(void *) {
  m0764_count = 0;
  m0764_errors = 0;
  while (m0764_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0764_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0764_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0764_start(const String &q) {
  if (m0764_running)
    return false;
  m0764_running = true;
  xTaskCreate(m0764_run, "ft_sm_fuzz", 4096, nullptr, 5, &m0764_task);
  return true;
}

static void m0764_stop() {
  m0764_running = false;
}

static void m0764_routes() {
  extern WebServer server;
  server.on("/api/ft sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ft sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ft sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ft sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ft sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0764_running ? 1 : 0) + ",\"count\":" +
                    String(m0764_count) + ",\"errors\":" + String(m0764_errors) + "}");
  });
}
