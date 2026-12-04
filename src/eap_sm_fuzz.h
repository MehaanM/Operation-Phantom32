#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_sm_fuzz: Fuzz the 802.1X EAP state machine
static bool m0762_running = false;
static TaskHandle_t m0762_task = nullptr;
static uint32_t m0762_count = 0;
static uint32_t m0762_errors = 0;

static void m0762_run(void *) {
  m0762_count = 0;
  m0762_errors = 0;
  while (m0762_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0762_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0762_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0762_start(const String &q) {
  if (m0762_running)
    return false;
  m0762_running = true;
  xTaskCreate(m0762_run, "eap_sm_fuzz", 4096, nullptr, 5, &m0762_task);
  return true;
}

static void m0762_stop() {
  m0762_running = false;
}

static void m0762_routes() {
  extern WebServer server;
  server.on("/api/eap sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0762_running ? 1 : 0) + ",\"count\":" +
                    String(m0762_count) + ",\"errors\":" + String(m0762_errors) + "}");
  });
}
