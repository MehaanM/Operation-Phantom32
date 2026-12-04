#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// secondary_channel_inject: Inject secondary channel offset changes
static bool m0646_running = false;
static TaskHandle_t m0646_task = nullptr;
static uint32_t m0646_count = 0;
static uint32_t m0646_errors = 0;

static void m0646_run(void *) {
  m0646_count = 0;
  m0646_errors = 0;
  while (m0646_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0646_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0646_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0646_start(const String &q) {
  if (m0646_running)
    return false;
  m0646_running = true;
  xTaskCreate(m0646_run, "secondary_channel_inject", 4096, nullptr, 5, &m0646_task);
  return true;
}

static void m0646_stop() {
  m0646_running = false;
}

static void m0646_routes() {
  extern WebServer server;
  server.on("/api/secondary channel inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("secondary channel inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/secondary channel inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("secondary channel inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/secondary channel inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0646_running ? 1 : 0) + ",\"count\":" +
                    String(m0646_count) + ",\"errors\":" + String(m0646_errors) + "}");
  });
}
