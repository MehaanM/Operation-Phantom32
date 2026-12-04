#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_hash_to_elem: Test SAE hash-to-element method timing
static bool m0726_running = false;
static TaskHandle_t m0726_task = nullptr;
static uint32_t m0726_count = 0;
static uint32_t m0726_errors = 0;

static void m0726_run(void *) {
  m0726_count = 0;
  m0726_errors = 0;
  while (m0726_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0726_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0726_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0726_start(const String &q) {
  if (m0726_running)
    return false;
  m0726_running = true;
  xTaskCreate(m0726_run, "sae_hash_to_elem", 4096, nullptr, 5, &m0726_task);
  return true;
}

static void m0726_stop() {
  m0726_running = false;
}

static void m0726_routes() {
  extern WebServer server;
  server.on("/api/sae hash to elem/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae hash to elem", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae hash to elem/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae hash to elem");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae hash to elem/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0726_running ? 1 : 0) + ",\"count\":" +
                    String(m0726_count) + ",\"errors\":" + String(m0726_errors) + "}");
  });
}
