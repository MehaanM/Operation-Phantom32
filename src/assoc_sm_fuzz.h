#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// assoc_sm_fuzz: Fuzz the 802.11 association state machine
static bool m0761_running = false;
static TaskHandle_t m0761_task = nullptr;
static uint32_t m0761_count = 0;
static uint32_t m0761_errors = 0;

static void m0761_run(void *) {
  m0761_count = 0;
  m0761_errors = 0;
  while (m0761_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0761_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0761_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0761_start(const String &q) {
  if (m0761_running)
    return false;
  m0761_running = true;
  xTaskCreate(m0761_run, "assoc_sm_fuzz", 4096, nullptr, 5, &m0761_task);
  return true;
}

static void m0761_stop() {
  m0761_running = false;
}

static void m0761_routes() {
  extern WebServer server;
  server.on("/api/assoc sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("assoc sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/assoc sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("assoc sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/assoc sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0761_running ? 1 : 0) + ",\"count\":" +
                    String(m0761_count) + ",\"errors\":" + String(m0761_errors) + "}");
  });
}
