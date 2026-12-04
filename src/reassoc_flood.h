#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// reassoc_flood: Flood AP with re-association requests from random MACs
static bool m0603_running = false;
static TaskHandle_t m0603_task = nullptr;
static uint32_t m0603_count = 0;
static uint32_t m0603_errors = 0;

static void m0603_run(void *) {
  m0603_count = 0;
  m0603_errors = 0;
  while (m0603_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0603_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0603_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0603_start(const String &q) {
  if (m0603_running)
    return false;
  m0603_running = true;
  xTaskCreate(m0603_run, "reassoc_flood", 4096, nullptr, 5, &m0603_task);
  return true;
}

static void m0603_stop() {
  m0603_running = false;
}

static void m0603_routes() {
  extern WebServer server;
  server.on("/api/reassoc flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("reassoc flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/reassoc flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("reassoc flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/reassoc flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0603_running ? 1 : 0) + ",\"count\":" +
                    String(m0603_count) + ",\"errors\":" + String(m0603_errors) + "}");
  });
}
