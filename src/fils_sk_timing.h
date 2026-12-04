#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fils_sk_timing: Time FILS Shared Key auth to identify AP implementation
static bool m0813_running = false;
static TaskHandle_t m0813_task = nullptr;
static uint32_t m0813_count = 0;
static uint32_t m0813_errors = 0;

static void m0813_run(void *) {
  m0813_count = 0;
  m0813_errors = 0;
  while (m0813_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0813_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0813_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0813_start(const String &q) {
  if (m0813_running)
    return false;
  m0813_running = true;
  xTaskCreate(m0813_run, "fils_sk_timing", 4096, nullptr, 5, &m0813_task);
  return true;
}

static void m0813_stop() {
  m0813_running = false;
}

static void m0813_routes() {
  extern WebServer server;
  server.on("/api/fils sk timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fils sk timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fils sk timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fils sk timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils sk timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0813_running ? 1 : 0) + ",\"count\":" +
                    String(m0813_count) + ",\"errors\":" + String(m0813_errors) + "}");
  });
}
