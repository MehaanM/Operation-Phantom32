#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dpp_sm_fuzz: Fuzz the DPP (Device Provisioning Protocol) state machine
static bool m0769_running = false;
static TaskHandle_t m0769_task = nullptr;
static uint32_t m0769_count = 0;
static uint32_t m0769_errors = 0;

static void m0769_run(void *) {
  m0769_count = 0;
  m0769_errors = 0;
  while (m0769_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0769_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0769_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0769_start(const String &q) {
  if (m0769_running)
    return false;
  m0769_running = true;
  xTaskCreate(m0769_run, "dpp_sm_fuzz", 4096, nullptr, 5, &m0769_task);
  return true;
}

static void m0769_stop() {
  m0769_running = false;
}

static void m0769_routes() {
  extern WebServer server;
  server.on("/api/dpp sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dpp sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dpp sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dpp sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dpp sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0769_running ? 1 : 0) + ",\"count\":" +
                    String(m0769_count) + ",\"errors\":" + String(m0769_errors) + "}");
  });
}
