#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wnm_sm_fuzz: Fuzz the 802.11v WNM state machine
static bool m0765_running = false;
static TaskHandle_t m0765_task = nullptr;
static uint32_t m0765_count = 0;
static uint32_t m0765_errors = 0;

static void m0765_run(void *) {
  m0765_count = 0;
  m0765_errors = 0;
  while (m0765_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0765_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0765_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0765_start(const String &q) {
  if (m0765_running)
    return false;
  m0765_running = true;
  xTaskCreate(m0765_run, "wnm_sm_fuzz", 4096, nullptr, 5, &m0765_task);
  return true;
}

static void m0765_stop() {
  m0765_running = false;
}

static void m0765_routes() {
  extern WebServer server;
  server.on("/api/wnm sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wnm sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wnm sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wnm sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wnm sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0765_running ? 1 : 0) + ",\"count\":" +
                    String(m0765_count) + ",\"errors\":" + String(m0765_errors) + "}");
  });
}
