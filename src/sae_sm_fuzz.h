#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_sm_fuzz: Fuzz the WPA3-SAE state machine
static bool m0763_running = false;
static TaskHandle_t m0763_task = nullptr;
static uint32_t m0763_count = 0;
static uint32_t m0763_errors = 0;

static void m0763_run(void *) {
  m0763_count = 0;
  m0763_errors = 0;
  while (m0763_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0763_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0763_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0763_start(const String &q) {
  if (m0763_running)
    return false;
  m0763_running = true;
  xTaskCreate(m0763_run, "sae_sm_fuzz", 4096, nullptr, 5, &m0763_task);
  return true;
}

static void m0763_stop() {
  m0763_running = false;
}

static void m0763_routes() {
  extern WebServer server;
  server.on("/api/sae sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0763_running ? 1 : 0) + ",\"count\":" +
                    String(m0763_count) + ",\"errors\":" + String(m0763_errors) + "}");
  });
}
