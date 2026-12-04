#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_load_history: AP load element value history for trend analysis
static bool m0693_running = false;
static TaskHandle_t m0693_task = nullptr;
static uint32_t m0693_count = 0;
static uint32_t m0693_errors = 0;

static void m0693_run(void *) {
  m0693_count = 0;
  m0693_errors = 0;
  while (m0693_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0693_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0693_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0693_start(const String &q) {
  if (m0693_running)
    return false;
  m0693_running = true;
  xTaskCreate(m0693_run, "ap_load_history", 4096, nullptr, 5, &m0693_task);
  return true;
}

static void m0693_stop() {
  m0693_running = false;
}

static void m0693_routes() {
  extern WebServer server;
  server.on("/api/ap load history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap load history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap load history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap load history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap load history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0693_running ? 1 : 0) + ",\"count\":" +
                    String(m0693_count) + ",\"errors\":" + String(m0693_errors) + "}");
  });
}
