#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_hunting_peck: Test SAE hunting-and-pecking timing oracle
static bool m0727_running = false;
static TaskHandle_t m0727_task = nullptr;
static uint32_t m0727_count = 0;
static uint32_t m0727_errors = 0;

static void m0727_run(void *) {
  m0727_count = 0;
  m0727_errors = 0;
  while (m0727_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0727_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0727_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0727_start(const String &q) {
  if (m0727_running)
    return false;
  m0727_running = true;
  xTaskCreate(m0727_run, "sae_hunting_peck", 4096, nullptr, 5, &m0727_task);
  return true;
}

static void m0727_stop() {
  m0727_running = false;
}

static void m0727_routes() {
  extern WebServer server;
  server.on("/api/sae hunting peck/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae hunting peck", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae hunting peck/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae hunting peck");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae hunting peck/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0727_running ? 1 : 0) + ",\"count\":" +
                    String(m0727_count) + ",\"errors\":" + String(m0727_errors) + "}");
  });
}
